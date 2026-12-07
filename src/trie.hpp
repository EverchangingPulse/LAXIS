#pragma once
#include "lisp.hpp"
namespace lisp {
void install_trie(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
}
