#include "lisp.hpp"
#include <sstream>
#include <iostream>
using namespace lisp;
int main(){
    int checks=0;
    auto check=[&](bool ok){if(!ok)throw Error("device assertion failed at "+std::to_string(checks+1));++checks;};
    auto reject=[&](auto fn){try{fn();}catch(const Error&){++checks;return;}throw Error("expected device rejection");};
    std::istringstream input;std::ostringstream output;Runtime rt(input,output);
    auto eval=[&](const std::string& s){return rt.eval(read_one(s));};
    check(list(eval("(device-capabilities)")).size()==1);
    check(integer(eval("(device-call \"time\")"))>0);
    reject([&]{eval("(device-call \"camera-photo\" \"0\")");});
    reject([&]{eval("(device-call 'time)");});
    reject([&]{eval("(device-capabilities 1)");});
    int calls=0;
    rt.set_device_provider([&](Runtime&,Environment&,const List& a)->Value{++calls;if(*std::get<Text>(a[0].data).storage=="capabilities")return List{Value(List{std::string("torch"),std::string("disabled"),std::string("test")})};if(*std::get<Text>(a[0].data).storage=="battery")return List{std::int64_t(42)};throw Error("permission denied");});
    check(list(eval("(device-capabilities)")).size()==2);
    check(integer(list(eval("(device-call \"battery\")"))[0])==42);
    reject([&]{eval("(device-call \"torch\" true)");});
    auto prior=calls;rt.begin_validation(1000);
    reject([&]{eval("(device-call \"battery\")");});
    reject([&]{eval("(device-capabilities)");});rt.end_validation();check(calls==prior);
    Runtime isolated;reject([&]{isolated.eval(read_one("(device-call \"time\")"));});
    std::cout<<checks<<" device primitive checks passed\n";
}
