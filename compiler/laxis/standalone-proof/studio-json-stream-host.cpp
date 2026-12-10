// Offline oracle for the exact encoder linked into Android's lisp_core.
#include "ide_host.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
std::string reference(const lisp::Value& v) {
    if(auto w=std::get_if<int64_t>(&v.data))return std::to_string(*w);
    if(auto b=std::get_if<bool>(&v.data))return *b?"true":"false";
    if(lisp::is_list(v)) {
        std::string out="[";
        bool first=true;
        for(const auto& item:lisp::list(v)) {
            if(!first)out+=',';
            first=false;
            out+=reference(item);
        }
        return out+"]";
    }
    const std::string* text=nullptr;
    if(const auto t=std::get_if<lisp::Text>(&v.data))text=t->storage.get();
    if(const auto s=std::get_if<lisp::Symbol>(&v.data))text=&s->name();
    if(!text)throw lisp::Error("UI model contains unsupported value");
    std::string out="\"";
    constexpr char hex[]="0123456789abcdef";
    for(unsigned char c:*text) {
        if(c==34||c==92)out+='\\';
        if(c<32) {out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}
        else out+=static_cast<char>(c);
    }
    return out+'"';
}
void require(bool ok,const char* context) {
    if(!ok)throw lisp::Error(context);
}
std::string verify(const lisp::Value& value,const char* context) {
    auto result=lisp::IdeHost::json(value);
    require(result==reference(value),context);
    return result;
}
}

int main(int argc,char** argv) {
    try {
        require(argc==3,"expected Studio source and prepared workspace");
        using namespace lisp;
        std::ifstream source(argv[1],std::ios::binary);
        require(bool(source),"Studio source missing");
        const std::string program{std::istreambuf_iterator<char>(source),{}};
        std::string bytes="éあ🔧";
        for(unsigned n=0;n<256;++n)bytes+=static_cast<char>(n);
        verify(List{true,false,bytes,Nil{},Symbol{"name"},std::numeric_limits<int64_t>::min(),
                    std::numeric_limits<int64_t>::max(),int64_t{0}},
               "Unicode/control or signed integer reply mismatch");
        std::string large(17*1024*1024,'x');
        large[65536]=0;
        verify(large,"reply larger than the fixed standalone wire buffer");
        List wide;
        for(int64_t i=0;i<20000;++i)wide.emplace_back(i);
        verify(wide,"more elements than the standalone value arena");
        Value deep=Value(std::string("bottom"));
        for(unsigned i=0;i<1024;++i)deep=List{std::move(deep)};
        const auto deep_reply=IdeHost::json(deep);
        require(deep_reply==std::string(1024,'[')+"\"bottom\""+std::string(1024,']'),"deep array");
        for(const Value& invalid:{Value(Unit{}),Value(List{true,Unit{}}),
                                 cons(std::string("head"),std::string("improper tail"))}) {
            bool refused=false;
            try {(void)IdeHost::json(invalid);}
            catch(const Error& e){refused=std::string_view(e.what())=="UI model contains unsupported value";}
            require(refused,"unsupported values and improper lists must fail");
        }
        auto self=std::get<Pair>(cons(true,Nil{}).data);
        self->tail=self;
        bool cycle_refused=false;
        try {(void)IdeHost::json(self);}catch(const Error&){cycle_refused=true;}
        self->tail=Nil{};
        require(cycle_refused,"cyclic array must fail");

        IdeHost host(argv[2],program);
        const auto init=verify(List{true,host.dispatch("init","(360 780 \"LAXIS encoding check\")","")},
                               "actual startup reply mismatch");
        const auto next=verify(List{true,host.dispatch("adaptive-search","","")},
                               "actual navigation reply mismatch");
        require(init.find("IDE error during init")==std::string::npos,"Studio did not initialize");
        require(next!=init && next.find("Workspace Search")!=std::string::npos,"Search event did not reach Studio");
        std::cout << "PASS: actual Studio init/Search, large replies, UTF-8/control bytes, signed bounds and failures" << std::endl;
        // The static Bionic/QEMU fixture faults in legacy Studio teardown
        // after successful dispatch, even with no call to the new encoder.
        // This subprocess checks the replies, not the Android lifecycle.
        std::_Exit(0);
    } catch (const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
