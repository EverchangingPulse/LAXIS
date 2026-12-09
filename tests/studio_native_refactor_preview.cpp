#include "ide_host.hpp"
#include "editor_refactor_service.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
std::string read(const char* name){
    std::ifstream input(name,std::ios::binary);
    if(!input)throw std::runtime_error("missing native refactor fixture");
    return {std::istreambuf_iterator<char>{input},{}};
}
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    require(argc==3,"pass exact native refactoring source and image");
    EditorRefactorService service(read(argv[1]),read(argv[2]));
    const std::string source="; café 😀\r\n[defn combine [x y] [+ y [* x 2]]]";
    const std::string selected="[+ y [* x 2]]";
    const auto begin=source.find(selected), end=begin+selected.size();
    const auto result=list(service.preview(source,begin,end,"mix-values"));
    require(result.size()==3&&symbol(result[0])=="ok","unexpected native preview status");
    require(result[1]==Value(List{Symbol{"y"},Symbol{"x"}}),"wrong ordered captures");
    const auto edits=list(result[2]);
    require(edits.size()==2,"wrong edit count");
    std::string transformed=source;
    for(const auto& row:edits){
        const auto edit=list(row);
        const auto a=static_cast<std::size_t>(integer(edit[0])),b=static_cast<std::size_t>(integer(edit[1]));
        const auto expected=*std::get<Text>(edit[2].data).storage;
        require(transformed.substr(a,b-a)==expected,"preview expected slice mismatches");
        transformed.replace(a,b-a,*std::get<Text>(edit[3].data).storage);
    }
    require(transformed.find("; café 😀\r\n[defn combine [x y] [mix-values y x]]")!=std::string::npos,
            "refactor changed doc comments or brackets");
    std::istringstream input;
    std::ostringstream output;
    Runtime before(input,output),after(input,output);
    std::istringstream originalProgram(source), changedProgram(transformed);
    before.execute(originalProgram); after.execute(changedProgram);
    require(before.eval(read_one("(combine 7 11)"))==after.eval(read_one("(combine 7 11)")),
            "refactor changed evaluation");
    const auto rejected=[&](std::string_view text,std::size_t a,std::size_t b,const std::string& name){
        try{(void)service.preview(text,a,b,name);}catch(const Error&){return;}
        throw std::runtime_error("refactor unexpectedly accepted an invalid scope or name");
    };
    rejected(source,begin,end,"y");
    rejected(source,begin,end,"if");
    rejected(source,begin+1,end,"other");
    rejected(source+"\n(set + 0)",begin,end,"other");
    std::cout<<"PASS: native whole-selection extraction, closed scope, name leases, and exact UTF-8 edits\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
