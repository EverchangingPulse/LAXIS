#include "compact_vm_test_access.hpp"
#include <fstream>
#include <iostream>
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    try {
        lisp::Runtime runtime(std::cin, std::cout);
        lisp::CompactVmTestAccess::enable(runtime);
        for (int i = 1; i < argc; ++i) {
            std::ifstream input(argv[i]);
            if (!input) throw lisp::Error(std::string("cannot open source file: ") + argv[i]);
            runtime.execute(input, argv[i]);
        }
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
