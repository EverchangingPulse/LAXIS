#pragma once
#include "lisp.hpp"
namespace lisp {
void install_graph_collections(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
}
