// Exercise the candidate reader through real Studio layout commands in an
// isolated ARM64 process. The production Studio asset is not rewritten.
#include "ide_host.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
namespace fs=std::filesystem;
using namespace lisp;
void require(bool ok,const char* context) {
    if(!ok)throw Error(context);
}
std::string read(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    require(bool(in),"Missing layout fixture");
    return {std::istreambuf_iterator<char>(in),{}};
}
void write(const fs::path& path,const std::string& data) {
    std::ofstream out(path,std::ios::binary);
    require(bool(out<<data),"Cannot prepare layout fixture");
}
void replace(std::string& text,std::string_view old,std::string_view next) {
    const auto at=text.find(old);
    require(at!=std::string::npos,"Expected Studio source boundary");
    text.replace(at,old.size(),next);
}
std::string use_reference_reader(std::string program) {
    replace(program,"(defn layout-validate (source)\n  (let ((parsed (%layout-lxd-read source)))",
                    "(defn layout-validate (source)\n  (let ((parsed (lxd-read source)))");
    return program;
}
std::string brackets(std::string text) {
    bool quoted=false,escaped=false,comment=false;
    for(char& c:text) {
        if(comment){if(c=='\n')comment=false;continue;}
        if(quoted){
            if(escaped){escaped=false;continue;}
            if(c=='\\'){escaped=true;continue;}
            if(c=='"')quoted=false;
        }else if(c==';')comment=true;
        else if(c=='"')quoted=true;
        else if(c=='(')c='[';
        else if(c==')')c=']';
    }
    return text;
}
std::string legacy(std::string document) {
    auto envelope=list(read_one(document));
    auto sections=list(list(envelope.at(3)).at(1));
    std::erase_if(sections,[](const Value& value){
        const auto* pair=std::get_if<Pair>(&value.data);
        const auto* key=pair?std::get_if<Symbol>(&(*pair)->head.data):nullptr;
        return key&&(key->name()=="compact"||key->name()=="wide"||key->name()=="expanded");
    });
    for(auto& section:sections) {
        if(!is_list(section)||section==Value(Nil{}))continue;
        if(car(section)!=Value(Symbol{"root"}))continue;
        auto pair=list(section);
        auto root=list(pair.at(1));
        for(std::size_t n=0;n<250;++n)
            root.emplace_back(List{Symbol{"label"},int64_t{-20},std::string("muted"),std::string("legacy-wide-row")});
        pair[1]=std::move(root);
        section=std::move(pair);
    }
    envelope[3]=List{Symbol{"payload"},std::move(sections)};
    return repr(envelope);
}
std::string dispatch(IdeHost& host,const char* op,const char* args="") {
    return IdeHost::json(host.dispatch(op,args,""));
}
}

// Count entries to the actual compiled parser from this offline executable.
static std::size_t layout_parse_calls=0;
extern "C" int64_t __real_laxis_reader_layout_tree(void*,void*);
extern "C" int64_t __wrap_laxis_reader_layout_tree(void* arena,void* cursor) {
    ++layout_parse_calls;
    return __real_laxis_reader_layout_tree(arena,cursor);
}

int main(int argc,char** argv) {
    try {
        require(argc==5||argc==6,"Usage: PROBE MODE STUDIO_SOURCE STOCK_LAYOUT WORKSPACE [NATIVE_STARTUP]");
        auto program=read(argv[2]);
        const auto stock=read(argv[3]);
        const std::string_view mode=argv[1];
        if(mode=="reference")program=use_reference_reader(std::move(program));
        if(mode=="native")require(argc==6,"Missing native Studio image");
        else require(argc==5&&(mode=="reference"||mode=="candidate"),"Invalid layout probe mode");
        const fs::path workspace=argv[4];
        const auto active=workspace/"ide/layout-active.lxd";
        const auto draft=workspace/"ide/layout.lxd";

        std::string image;
        std::optional<std::string_view> startup;
        IdeHost::StartupCompanions companions;
        if(mode=="native") {
            const fs::path bundle=argv[5];
            image=read(bundle/"studio.lxc");
            require(image.starts_with("LAXAOT1\n")||image.starts_with("LAXAOT2\n"),"Not a native startup image");
            startup=image;
            for(const auto& name:fs::directory_iterator(bundle/"src/lib")) {
                require(name.is_regular_file()&&!name.is_symlink()&&name.path().extension()==".lxs",
                        "Invalid native startup companion");
                companions.emplace("src/lib/"+name.path().filename().string(),read(name.path()));
            }
            require(companions.size()==6,"Missing Studio dependency");
        }
        IdeHost host(workspace,program,{},{},{},startup,companions);
        constexpr auto metrics="(360 780 \"layout fixture\")";
        const auto initial=dispatch(host,"init",metrics);
        require(initial.find("IDE error during init")==std::string::npos,"Studio initialization failed");
        const auto initial_active=read(active);
        std::cout<<initial<<'\n';

        auto changed=stock;
        replace(changed,"▶\\nRun","Réviser 🔧");
        changed=brackets(changed);
        changed.append(32768-changed.size(),' ');
        write(draft,changed);
        const auto calls_before_preview=layout_parse_calls;
        auto preview=dispatch(host,"layout-preview");
        require(mode=="reference"?layout_parse_calls==calls_before_preview:layout_parse_calls>calls_before_preview,
                "Preview did not use the expected reader route");
        require(preview.find("Réviser 🔧")!=std::string::npos&&read(active)==initial_active,
                "32 KiB bracket/Unicode preview did not preserve the active layout");
        std::cout<<preview<<'\n';
        auto applied=dispatch(host,"layout-apply");
        require(applied.find("Réviser 🔧")!=std::string::npos&&read(active)==changed,
                "Apply did not persist exact input bytes");
        std::cout<<applied<<'\n';

        write(draft,"[lxd (kind layout] bad)");
        (void)dispatch(host,"layout-apply");
        require(read(active)==changed,"A malformed draft overwrote the active layout");
        require(dispatch(host,"layout-status").find("Layout rejected:")!=std::string::npos,
                "Malformed layout did not report a rejection");

        IdeHost restart(workspace,program,{},{},{},startup,companions);
        auto restored=dispatch(restart,"init",metrics);
        require(restored.find("Réviser 🔧")!=std::string::npos,"Restart did not restore the bracket layout");
        std::cout<<restored<<'\n';

        auto legacy_source=legacy(stock);
        write(draft,legacy_source);
        auto wide=dispatch(restart,"layout-apply");
        require(wide.find("legacy-wide-row")!=std::string::npos&&read(active)==legacy_source,
                "Legacy layout with over 250 siblings was not accepted/rendered");
        require(mode=="reference"?layout_parse_calls==0:layout_parse_calls>=4,
                "Expected compiled parser visits were missing");
        std::cout<<wide<<std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<e.what()<<std::endl;
        return 1;
    }
}
