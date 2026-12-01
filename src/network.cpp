#include "lisp.hpp"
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
void Runtime::install_network(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind){
    auto network = [&bind](const std::string& name, Function::Native native) {
        bind(name,[native=std::move(native)](Runtime& rt,Environment& env,const List& a)->Value{
            if(rt.validation_fuel_)throw Error("network unavailable during candidate validation");
            return native(rt,env,a);
        });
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
    bind("text-length",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);return static_cast<std::int64_t>(str(a[0]).size());});
    bind("text-slice",[](Runtime&,Environment&,const List& a)->Value{arity(a,3);auto& text=str(a[0]);auto start=integer(a[1]),end=integer(a[2]);if(start<0||end<start||static_cast<uint64_t>(end)>text.size())throw Error("text index out of range");return text.substr(start,end-start);});
    bind("text-utf8-slice",[](Runtime&,Environment&,const List& a)->Value{
        arity(a,3);const auto& text=str(a[0]);auto start=integer(a[1]),end=integer(a[2]);
        if(start<0||end<start||static_cast<uint64_t>(end)>text.size())throw Error("text index out of range");
        auto continuation=[&](size_t i){return i<text.size()&&(static_cast<unsigned char>(text[i])&0xc0)==0x80;};
        while(start<end&&continuation(static_cast<size_t>(start)))++start;
        while(end>start&&continuation(static_cast<size_t>(end)))--end;
        if(start==end)return std::string{};
        return text.substr(static_cast<size_t>(start),static_cast<size_t>(end-start));
    });
    bind("text-valid-utf8?",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);return unicode::valid(str(a[0]));});
    bind("text-codepoint-length",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);return static_cast<int64_t>(unicode::codepoint_offsets(str(a[0])).size()-1);});
    bind("text-codepoint-ref",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);auto offsets=unicode::codepoint_offsets(str(a[0]));auto i=integer(a[1]);if(i<0||static_cast<uint64_t>(i)>=offsets.size()-1)throw Error("Unicode index out of range");size_t p=offsets[i];return static_cast<int64_t>(unicode::next(str(a[0]),p));});
    bind("text-codepoint-slice",[](Runtime&,Environment&,const List& a)->Value{arity(a,3);const auto& s=str(a[0]);return unicode::slice(s,unicode::codepoint_offsets(s),integer(a[1]),integer(a[2]));});
    bind("text-grapheme-length",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);return static_cast<int64_t>(unicode::grapheme_offsets(str(a[0])).size()-1);});
    bind("text-grapheme-slice",[](Runtime&,Environment&,const List& a)->Value{arity(a,3);const auto& s=str(a[0]);return unicode::slice(s,unicode::grapheme_offsets(s),integer(a[1]),integer(a[2]));});
    bind("text->codepoints",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);List out;for(auto c:unicode::decode(str(a[0])))out.emplace_back(static_cast<int64_t>(c));return out;});
    bind("codepoints->text",[](Runtime&,Environment&,const List& a)->Value{arity(a,1);std::string out;for(const auto& item:list(a[0])){auto c=integer(item);if(c<0||c>0x10ffff)throw Error("invalid Unicode scalar");unicode::append(out,static_cast<uint32_t>(c));}return out;});
    bind("text-find",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);auto pos=str(a[0]).find(str(a[1]));return pos==std::string::npos?std::int64_t(-1):static_cast<std::int64_t>(pos);});
    bind("text-contains?",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);return str(a[0]).find(str(a[1]))!=std::string::npos;});
    bind("text-prefix?",[](Runtime&,Environment&,const List& a)->Value{arity(a,2);return str(a[0]).starts_with(str(a[1]));});
}
}
