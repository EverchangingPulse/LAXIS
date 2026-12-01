#include "library_image.hpp"
#include <bit>
#include <sstream>
#include <string_view>
namespace lisp {
namespace {
constexpr std::string_view magic="NLIR2";
constexpr size_t limit=16*1024*1024;
constexpr size_t max_nodes=1000000;
std::uint64_t fingerprint(std::string_view s){std::uint64_t h=14695981039346656037ULL;for(unsigned char c:s){h^=c;h*=1099511628211ULL;}return h;}
void put(std::string& out,std::uint64_t n){for(int i=0;i<8;++i){out+=static_cast<char>(n&255);n>>=8;}}
void text(std::string& out,std::string_view s){put(out,s.size());out+=s;}
void encode(std::string& out,const Value& v,unsigned depth,size_t& nodes){
    if(depth>128||++nodes>max_nodes||out.size()>limit)throw Error("library image limit exceeded");
    if(std::holds_alternative<Unit>(v.data))out+='u';
    else if(auto p=std::get_if<std::int64_t>(&v.data)){out+='i';put(out,std::bit_cast<std::uint64_t>(*p));}
    else if(auto p=std::get_if<double>(&v.data)){out+='d';put(out,std::bit_cast<std::uint64_t>(*p));}
    else if(auto p=std::get_if<bool>(&v.data))out+=*p?'t':'f';
    else if(auto p=std::get_if<Symbol>(&v.data)){out+='s';text(out,p->name());}
    else if(auto p=std::get_if<Text>(&v.data)){out+='x';text(out,*p->storage);}
    else if(auto p=std::get_if<BigInt>(&v.data)){out+='b';auto n=repr_big(*p);n.pop_back();text(out,n);}
    else if(std::holds_alternative<Nil>(v.data))out+='n';
    else if(std::holds_alternative<Pair>(v.data)){
        out+='l';List items;auto tail=v;
        while(auto p=std::get_if<Pair>(&tail.data)){if(items.size()>=max_nodes)throw Error("library list too long");items.push_back((*p)->head);tail=(*p)->tail;}
        put(out,items.size());for(auto& x:items)encode(out,x,depth+1,nodes);encode(out,tail,depth+1,nodes);
    }else throw Error("unsupported library image value");
}
class Decoder {
    std::string_view input;size_t pos=0,nodes=0;
public:
    explicit Decoder(std::string_view s):input(s){}
    char byte(){if(pos==input.size())throw Error("truncated library image");return input[pos++];}
    std::uint64_t number(){std::uint64_t n=0;for(int i=0;i<8;++i)n|=std::uint64_t(static_cast<unsigned char>(byte()))<<(8*i);return n;}
    std::string string(){auto n=number();if(n>input.size()-pos)throw Error("truncated library image string");std::string s(input.substr(pos,n));pos+=n;return s;}
    bool done()const{return pos==input.size();}
    Value value(unsigned depth=0){
        if(depth>128||++nodes>max_nodes)throw Error("library image limit exceeded");
        switch(byte()){
            case 'u':return Unit{};case 't':return true;case 'f':return false;case 'n':return Nil{};
            case 'i':return std::bit_cast<std::int64_t>(number());case 'd':return std::bit_cast<double>(number());
            case 's':return Symbol{string()};case 'x':return string();case 'b':return parse_big(string());
            case 'l':{auto n=number();if(n>max_nodes-nodes||n>input.size()-pos)throw Error("invalid library list size");List items;items.reserve(n);while(n--)items.push_back(value(depth+1));auto tail=value(depth+1);for(auto it=items.rbegin();it!=items.rend();++it)tail=cons(*it,tail);return tail;}
            default:throw Error("invalid library image opcode");
        }
    }
};
}
std::string compile_library(const std::string& source){
    if(source.size()>limit)throw Error("library source too large");
    std::istringstream input(source);Reader reader(input);List forms;while(auto f=reader.next()){if(forms.size()>=max_nodes)throw Error("too many library forms");forms.push_back(*f);}
    std::string image(magic);put(image,fingerprint(source));put(image,forms.size());size_t nodes=0;for(auto& f:forms)encode(image,f,0,nodes);if(image.size()>limit)throw Error("library image too large");return image;
}
List decode_library(const std::string& source,const std::string& image){
    if(source.size()>limit||image.size()>limit||!image.starts_with(magic))throw Error("unsupported library image");
    Decoder d(std::string_view(image).substr(magic.size()));if(d.number()!=fingerprint(source))throw Error("stale library image");auto n=d.number();if(n>max_nodes||n>image.size())throw Error("invalid library form count");List forms;forms.reserve(n);while(n--)forms.push_back(d.value());if(!d.done())throw Error("trailing library image bytes");return forms;
}
Value execute_library(Runtime& runtime,const std::string& source,const std::string& image){
    List forms;try{forms=decode_library(source,image);}catch(const Error&){std::istringstream input(source);return runtime.execute(input);}
    Value result;for(auto& form:forms)result=runtime.eval(form);return result;
}
}
