#pragma once
#include "lisp.hpp"
namespace lisp {
struct CompactVmTestAccess {
    static void enable(Runtime& runtime) { runtime.install_console_bytecode(*runtime.global_); }
};
}
