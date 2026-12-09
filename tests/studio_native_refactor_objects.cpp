#include "editor_refactor_service.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace lisp;
std::string read(const char* path) {
    std::ifstream in(path,std::ios::binary);
    if(!in)throw Error("Missing packaged object refactoring fixture");
    return {std::istreambuf_iterator<char>{in},{}};
}
std::string applied(std::string original,Value plan) {
    const auto fields=list(plan);
    if(fields.size()!=3||symbol(fields[0])!="ok")throw Error("Unexpected native refactor refusal");
    for(const auto& row:list(fields[2])) {
        const auto edit=list(row);
        const auto begin=static_cast<std::size_t>(integer(edit[0]));
        const auto end=static_cast<std::size_t>(integer(edit[1]));
        if(original.substr(begin,end-begin)!=*std::get<Text>(edit[2].data).storage)
            throw Error("The native planner returned different expected bytes");
        original.replace(begin,end-begin,*std::get<Text>(edit[3].data).storage);
    }
    return original;
}
Value invoke_fixture(std::string text,std::string_view call) {
    std::istringstream input,source(std::move(text));
    std::ostringstream output;
    Runtime runtime(input,output);
    runtime.execute(source);
    return runtime.eval(read_one(std::string(call)));
}
int main(int argc,char** argv) try {
    if(argc!=5)throw Error("Pass Method source/image and Class source/image pairs");
    EditorRefactorService method(read(argv[1]),read(argv[2]),"editor-refactor-method-native.lxs");
    const std::string selection="[- (raw-slot a 'n) (raw-slot b 'n)]";
    const std::string methods="; UTF-8 café\n(defclass NumberBox () (n))\n"
        "(defclass SmallBox (NumberBox) ())\n(defgeneric delta-code (x y))\n"
        "(defmethod delta-code ((x NumberBox) y) y)\n"
        "[defmethod delta-code [[a NumberBox] [b SmallBox]] "+selection+"]\n";
    const auto i=methods.find(selection);
    const auto generated=applied(methods,method.preview_method(methods,i,i+selection.size(),"delta-inner"));
    constexpr auto compare="(delta-code (new NumberBox 9) (new SmallBox 4))";
    if(invoke_fixture(methods,compare)!=invoke_fixture(generated,compare))
        throw Error("Native Method changed method dispatch results");

    EditorRefactorService cls(read(argv[3]),read(argv[4]),"editor-refactor-class-native.lxs");
    const std::string expression="[+ x y]";
    const std::string functions="; UTF-8 café\r\n(defn combine (x y) "+expression+")\r\n";
    const auto n=functions.find(expression);
    const auto refactored=applied(functions,cls.preview_class(functions,n,n+expression.size(),"parcel","compute-total"));
    if(invoke_fixture(functions,"(combine 7 11)")!=invoke_fixture(refactored,"(combine 7 11)"))
        throw Error("Native Class changed caller results");
    bool refused=false;
    try{(void)cls.preview_class(functions,n,n+expression.size(),"parcel","parcel");}
    catch(const Error&){refused=true;}
    if(!refused)throw Error("Native Class accepted colliding type and operation names");
    std::cout<<"PASS: native Method and Class exact preview, authority, and interpreted parity\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
