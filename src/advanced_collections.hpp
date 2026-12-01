#pragma once
#include "lisp.hpp"
namespace lisp {
void validate_collection_data(const Value& value);
void install_advanced_collections(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind);
}
