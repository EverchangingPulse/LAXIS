#pragma once
#include "lisp.hpp"
namespace lisp {
void install_bytecode_vm(Runtime&,Environment&,
    const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
#ifdef LAXIS_PORT_AOT
bool original_console_bytecode_link(const Value&);
bool original_console_bytecode_link(const Function&);
Value checked_console_vm_service(Runtime&,Environment&,bool run);
Value prepare_checked_console_vm_closure(Runtime&,Environment&,const Value& lambda);
#endif
}
