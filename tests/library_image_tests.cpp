#include "library_image.hpp"
#include <sstream>
#include <iostream>
int main(){
    size_t checks=0;
    auto check=[&](bool ok){if(!ok)throw lisp::Error("library image test failed");++checks;};
    auto rejects=[&](auto action){try{action();}catch(const lisp::Error&){++checks;return;}throw lisp::Error("invalid image accepted");};
    std::string source="(defn answer () 42)\n'(unit true false nil -9223372036854775808 1.25 12345678901234567890n \"éλ\" (1 . 2))";
    auto image=lisp::compile_library(source);
    check(image==lisp::compile_library(source));
    auto forms=lisp::decode_library(source,image);check(forms.size()==2);
    std::istringstream src(source),in;std::ostringstream out;
    lisp::Runtime direct(in,out),cached(in,out);
    check(direct.execute(src)==lisp::execute_library(cached,source,image));
    check(cached.eval(lisp::read_one("(answer)"))==lisp::Value(std::int64_t(42)));
    rejects([&]{lisp::decode_library(source+" ",image);});
    rejects([&]{lisp::decode_library(source,image.substr(0,image.size()-1));});
    rejects([&]{lisp::decode_library(source,image+"x");});
    rejects([&]{lisp::decode_library(source,"NLIR1"+image.substr(5));});
    lisp::Runtime fallback(in,out);
    check(lisp::execute_library(fallback,"(+ 20 23)",image)==lisp::Value(std::int64_t(43)));
    std::istringstream again(source);check(lisp::execute_library(fallback,source,"")==direct.execute(again));
    std::cout<<checks<<" library image checks passed\n";
}
