#pragma once
#include "lisp.hpp"
namespace lisp {
// Only for verified, side-effect-free Studio bytecode with canonical operators.
// A miss has no effects and must run the original body.
std::optional<Value> try_studio_bytecode(const Value& bytecode, const List& arguments);
void install_bytecode_vm(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
}
