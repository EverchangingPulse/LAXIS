#pragma once
#include "lisp.hpp"
namespace lisp {
std::string compile_library(const std::string& source);
List decode_library(const std::string& source, const std::string& image);
Value execute_library(Runtime& runtime, const std::string& source, const std::string& image);
}
