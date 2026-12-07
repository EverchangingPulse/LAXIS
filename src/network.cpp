#include "lisp.hpp"
#include "native-pair-bindings.hpp"
#include "unicode.hpp"
#include <cerrno>
#include <cstring>
#include <netdb.h>
#include <sys/socket.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <thread>

namespace lisp {
class NetworkSocket {
    int fd_;
    std::thread::id owner_=std::this_thread::get_id();
public:
    explicit NetworkSocket(int fd):fd_(fd){}
    ~NetworkSocket(){if(fd_>=0)::close(fd_);}
    int fd() const {if(owner_!=std::this_thread::get_id())throw Error("socket belongs to another thread");if(fd_<0)throw Error("socket closed");return fd_;}
    void close(){if(owner_!=std::this_thread::get_id())throw Error("socket belongs to another thread");if(fd_>=0){::close(fd_);fd_=-1;}}
};
namespace {
constexpr size_t limit=1024*1024;
void arity(const List& a,size_t n){if(a.size()!=n)throw Error("incorrect network argument count");}
const std::string& str(const Value& v){if(auto p=std::get_if<Text>(&v.data))return *p->storage;throw Error("expected text");}
std::shared_ptr<NetworkSocket> handle(const Value& v){if(auto p=std::get_if<std::shared_ptr<NetworkSocket>>(&v.data))return *p;throw Error("expected socket");}
std::shared_ptr<NetworkSocket> connect_to(const std::string& host,std::int64_t port,int type){
    if(host.empty()||host.size()>253||host.find('\0')!=std::string::npos||port<1||port>65535)throw Error("invalid host or port");
    addrinfo hints{};hints.ai_family=AF_UNSPEC;hints.ai_socktype=type;addrinfo* addresses=nullptr;
    if(getaddrinfo(host.c_str(),std::to_string(port).c_str(),&hints,&addresses)!=0)throw Error("host resolution failed");
    std::unique_ptr<addrinfo,decltype(&freeaddrinfo)> guard(addresses,freeaddrinfo);
    for(auto* a=addresses;a;a=a->ai_next){
        int fd=::socket(a->ai_family,a->ai_socktype|SOCK_CLOEXEC,a->ai_protocol);if(fd<0)continue;
        auto connection=std::make_shared<NetworkSocket>(fd);int flags=fcntl(fd,F_GETFL);if(flags<0||fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0)continue;
        int rc=::connect(fd,a->ai_addr,a->ai_addrlen);
        if(rc<0&&errno==EINPROGRESS){pollfd p{fd,POLLOUT,0};rc=poll(&p,1,5000);int error=0;socklen_t len=sizeof(error);if(rc<=0||getsockopt(fd,SOL_SOCKET,SO_ERROR,&error,&len)<0||error)continue;rc=0;}
        if(rc<0||fcntl(fd,F_SETFL,flags)<0)continue;
        timeval timeout{5,0};if(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout))<0||setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout))<0)continue;
        return connection;
    }
    throw Error("socket connection failed");
}
std::string receive(const std::shared_ptr<NetworkSocket>& socket,bool line){
    std::string out;char data[4096];
    for(;;){auto n=recv(socket->fd(),data,line?1:sizeof(data),0);if(n<0){if(errno==EINTR)continue;throw Error("socket read failed or timed out");}if(n==0){if(line&&out.empty())throw Error("socket end of stream");break;}if(line&&data[0]=='\n')break;if(out.size()+static_cast<size_t>(n)>limit)throw Error("socket response exceeds 1 MiB");out.append(data,n);}
    if(line&&!out.empty()&&out.back()=='\r')out.pop_back();return out;
}
std::int64_t send_all(const std::shared_ptr<NetworkSocket>& socket,const std::string& data){
    if(data.size()>limit)throw Error("socket request exceeds 1 MiB");size_t offset=0;
    while(offset<data.size()){auto n=send(socket->fd(),data.data()+offset,data.size()-offset,MSG_NOSIGNAL);if(n<0&&errno==EINTR)continue;if(n<=0)throw Error("socket write failed or timed out");offset+=static_cast<size_t>(n);}return static_cast<std::int64_t>(offset);
}
}
std::int64_t native_pair::text_byte_length(const Value& value) {
    return static_cast<std::int64_t>(str(value).size());
}
Value native_pair::TextLengthEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,1);
    return text_byte_length(args[0]);
}
std::int64_t native_pair::text_codepoint_length(const Value& value) {
    const auto& text=str(value);
    std::size_t count=0;
    for (std::size_t offset=0;offset<text.size();++count) unicode::next(text,offset);
    return static_cast<std::int64_t>(count);
}
Value native_pair::TextCodepointLengthEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,1);
    return text_codepoint_length(args[0]);
}
std::int64_t native_pair::text_grapheme_length(const Value& value) {
    return static_cast<std::int64_t>(unicode::grapheme_offsets(str(value)).size()-1);
}
std::string native_pair::text_grapheme_slice(const Value& value,const Value& first,const Value& past) {
    const auto& text=str(value);
    return unicode::slice(text,unicode::grapheme_offsets(text),integer(first),integer(past));
}
std::vector<std::uint32_t> native_pair::text_to_codepoints(const Value& value) {
    return unicode::decode(str(value));
}
std::string native_pair::codepoints_to_text(const Value& value) {
    std::string result;
    for (const auto& item:list(value)) {
        const auto scalar=integer(item);
        if (scalar<0||scalar>0x10ffff) throw Error("invalid Unicode scalar");
        unicode::append(result,static_cast<std::uint32_t>(scalar));
    }
    return result;
}
Value native_pair::TextGraphemeLengthEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,1);
    return text_grapheme_length(args[0]);
}
Value native_pair::TextGraphemeSliceEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,3);
    return text_grapheme_slice(args[0],args[1],args[2]);
}
Value native_pair::text_codepoint_list(const Value& value) {
    List result;
    for (auto scalar:text_to_codepoints(value)) result.emplace_back(static_cast<std::int64_t>(scalar));
    return result;
}
Value native_pair::TextToCodepointsEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,1);
    return text_codepoint_list(args[0]);
}
Value native_pair::CodepointsToTextEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,1);
    return codepoints_to_text(args[0]);
}
const char* native_pair::text_search_name(TextSearch operation) {
    switch (operation) {
    case TextSearch::Find: return "text-find";
    case TextSearch::Contains: return "text-contains?";
    case TextSearch::Prefix: return "text-prefix?";
    }
    throw Error("invalid native text search operation");
}
std::optional<native_pair::TextSearch> native_pair::text_search_operation(std::string_view name) {
    if (name == "text-find") return TextSearch::Find;
    if (name == "text-contains?") return TextSearch::Contains;
    if (name == "text-prefix?") return TextSearch::Prefix;
    return std::nullopt;
}
std::int64_t native_pair::text_search_result(TextSearch operation, std::string_view haystack, std::string_view needle) {
    switch (operation) {
    case TextSearch::Find: {
        const auto position=haystack.find(needle);
        return position==std::string_view::npos ? -1 : static_cast<std::int64_t>(position);
    }
    case TextSearch::Contains: return haystack.find(needle)!=std::string_view::npos;
    case TextSearch::Prefix: return haystack.starts_with(needle);
    }
    throw Error("invalid native text search operation");
}
template<native_pair::TextSearch Operation, bool Host>
Value native_pair::TextSearchEntry<Operation,Host>::operator()(Runtime&, Environment&, const List& args) const {
    if constexpr (Host) {
        if(args.size()!=2) throw Error("incorrect host argument count");
    } else {
        arity(args,2);
    }
    const auto value=text_search_result(Operation,str(args[0]),str(args[1]));
    if constexpr (Operation==TextSearch::Find) return value;
    else return value!=0;
}
template struct native_pair::TextSearchEntry<native_pair::TextSearch::Contains,true>;
template struct native_pair::TextSearchEntry<native_pair::TextSearch::Prefix,true>;
std::string_view native_pair::text_slice(TextSliceKind kind, const Value& value, const Value& first, const Value& last) {
    const auto& text=str(value);
    auto start=integer(first),end=integer(last);
    if (start<0 || end<start || static_cast<std::uint64_t>(end)>text.size())
        throw Error("text index out of range");
    if (kind==TextSliceKind::Utf8) {
        const auto continuation=[&](std::size_t i) {
            return i<text.size() && (static_cast<unsigned char>(text[i])&0xc0)==0x80;
        };
        while (start<end && continuation(static_cast<std::size_t>(start))) ++start;
        while (end>start && continuation(static_cast<std::size_t>(end))) --end;
    }
    return std::string_view{text}.substr(static_cast<std::size_t>(start),static_cast<std::size_t>(end-start));
}
Value native_pair::TextSliceEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,3);
    return std::string(text_slice(TextSliceKind::Bytes,args[0],args[1],args[2]));
}
Value native_pair::TextUtf8SliceEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,3);
    return std::string(text_slice(TextSliceKind::Utf8,args[0],args[1],args[2]));
}
bool native_pair::text_valid_utf8(const Value& value) {
    return unicode::valid(str(value));
}
std::int64_t native_pair::text_codepoint_ref(const Value& value,const Value& index) {
    const auto& text=str(value);
    const auto offsets=unicode::codepoint_offsets(text);
    const auto position=integer(index);
    if (position<0||static_cast<std::uint64_t>(position)>=offsets.size()-1)
        throw Error("Unicode index out of range");
    auto offset=offsets[position];
    return static_cast<std::int64_t>(unicode::next(text,offset));
}
std::string native_pair::text_codepoint_slice(const Value& value,const Value& first,const Value& past) {
    const auto& text=str(value);
    return unicode::slice(text,unicode::codepoint_offsets(text),integer(first),integer(past));
}
Value native_pair::TextValidUtf8Entry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,1);
    return text_valid_utf8(args[0]);
}
Value native_pair::TextCodepointRefEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,2);
    return text_codepoint_ref(args[0],args[1]);
}
Value native_pair::TextCodepointSliceEntry::operator()(Runtime&, Environment&, const List& args) const {
    arity(args,3);
    return text_codepoint_slice(args[0],args[1],args[2]);
}
void Runtime::install_network(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind){
    auto network = [&bind](const char* name, Function::Native native) {
        bind(name,native_pair::CheckedHostPrimitive{name,[native=std::move(native)]
            (Runtime& rt,Environment& env,const List& a)->Value {
                if(rt.validation_fuel_)throw Error("network unavailable during candidate validation");
                return native(rt,env,a);
            }});
    };
    network("tcp-connect",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);return connect_to(str(a[0]),integer(a[1]),SOCK_STREAM);});
    network("tcp-send",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);return send_all(handle(a[0]),str(a[1]));});
    network("tcp-set-timeout",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);auto seconds=integer(a[1]);if(seconds<1||seconds>120)throw Error("timeout must be 1..120 seconds");timeval timeout{static_cast<time_t>(seconds),0};int fd=handle(a[0])->fd();if(setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout))<0||setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout))<0)throw Error("cannot set socket timeout");return true;});
    network("tcp-read-line",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);return receive(handle(a[0]),true);});
    network("tcp-read-all",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);return receive(handle(a[0]),false);});
    network("socket-close",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);handle(a[0])->close();return true;});
    network("udp-exchange",[](Runtime&,Environment&,const List& a)->Value{
        arity(a,3);auto s=connect_to(str(a[0]),integer(a[1]),SOCK_DGRAM);auto& data=str(a[2]);if(data.size()>65507)throw Error("UDP datagram too large");
        auto n=send(s->fd(),data.data(),data.size(),MSG_NOSIGNAL);if(n<0||static_cast<size_t>(n)!=data.size())throw Error("UDP send failed");
        std::string response(65507,'\0');n=recv(s->fd(),response.data(),response.size(),0);if(n<0)throw Error("UDP read failed or timed out");response.resize(static_cast<size_t>(n));return response;
    });
    bind("text-length",native_pair::TextLengthEntry{});
    bind("text-slice",native_pair::TextSliceEntry{});
    bind("text-utf8-slice",native_pair::TextUtf8SliceEntry{});
    bind("text-valid-utf8?",native_pair::TextValidUtf8Entry{});
    bind("text-codepoint-length",native_pair::TextCodepointLengthEntry{});
    bind("text-codepoint-ref",native_pair::TextCodepointRefEntry{});
    bind("text-codepoint-slice",native_pair::TextCodepointSliceEntry{});
    bind("text-grapheme-length",native_pair::TextGraphemeLengthEntry{});
    bind("text-grapheme-slice",native_pair::TextGraphemeSliceEntry{});
    bind("text->codepoints",native_pair::TextToCodepointsEntry{});
    bind("codepoints->text",native_pair::CodepointsToTextEntry{});
    bind("text-find",native_pair::TextSearchEntry<native_pair::TextSearch::Find>{});
    bind("text-contains?",native_pair::TextSearchEntry<native_pair::TextSearch::Contains>{});
    bind("text-prefix?",native_pair::TextSearchEntry<native_pair::TextSearch::Prefix>{});
}
}
