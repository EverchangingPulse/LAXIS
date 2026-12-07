// Standalone benign host check. Build lisp_core in a private host directory with
// LISP_ENABLE_X11=OFF and LISP_ENABLE_PNG=OFF, then from the repository root:
// c++ -std=c++20 -Isrc tests/n07_console.cpp PRIVATE_BUILD/liblisp_core.a -pthread -o PRIVATE_BUILD/n07_console
// PRIVATE_BUILD/n07_console lib PRIVATE_BUILD
// Result parity here does not identify the private backend selected.
#include "ide_host.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using lisp::IdeHost;

int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::runtime_error("usage: n07_console LIB_DIR WORKSPACE_PARENT");
        const fs::path lib = argv[1];
        const fs::path workspace = fs::path(argv[2]) / ("n07-console-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if (!fs::create_directory(workspace)) throw std::runtime_error("workspace already exists");
        struct WorkspaceCleanup {
            fs::path path;
            ~WorkspaceCleanup() { std::error_code ignored; fs::remove_all(path, ignored); }
        } cleanup{workspace};
        fs::create_directories(workspace / "src/lib");
        for (const auto* name : {"sequence.lxs", "bytecode.lxs"})
            fs::copy_file(lib / name, workspace / "src/lib" / name);
        std::ofstream(workspace / "loaded.lxs")
            << "(defn loaded-id ((n :i64)) :i64 n)\n"
               "(list (loaded-id 3) (loaded-id 4) (add-pair 10 5))\n";

        IdeHost host(workspace, R"LXS(
            (defn dispatch (mode argument source)
              (if (= mode "console") (host-run-mixed source)
                  (if (= mode "test") (host-test source true)
                      (host-run source true))))
        )LXS");
        auto expect = [&](const char* description, const char* mode, const char* source,
                          bool success, const char* value) {
            const auto response = host.dispatch(mode, "", source);
            const auto result = lisp::list(response);
            auto fail = [&] { throw std::runtime_error(std::string(description) + ": " + lisp::repr(response)); };
            if (result.size() != 3) fail();
            const auto* ok = std::get_if<bool>(&result[0].data);
            const auto* output = std::get_if<lisp::Text>(&result[1].data);
            if (!ok || *ok != success || !output) fail();
            const auto& text = *output->storage;
            if (success ? text != value : text.find(value) == std::string::npos) fail();
            std::cout << "PASS " << description << '\n';
        };

        expect("ordinary project run", "run",
               "(defn ordinary ((n :i64)) :i64 n) (list (ordinary 5) (ordinary 7))", true, "(5 7)");
        expect("ordinary project run cannot see private VM", "run", "bytecode-vm-link", false, "bytecode-vm-link");
        expect("legacy mixed test flag does not expose private VM", "test", "bytecode-vm-link", false, "bytecode-vm-link");
        expect("console private VM primitive is not public", "console", "bytecode-vm-link", false, "bytecode-vm-link");
        expect("console private compile helper is not public", "console", "bytecode-compile-via-ir", false, "bytecode-compile-via-ir");
        expect("repeated direct typed identity, then indirect alias", "console", R"LXS(
            (defn identity-i64 ((n :i64)) :i64 n)
            (identity-i64 2)
            (def before-alias (identity-i64 3))
            (def alias-id identity-i64)
            (list before-alias (alias-id 7) (identity-i64 9))
        )LXS", true, "(3 7 9)");
        expect("loaded source and call into prior console binding", "console", R"LXS(
            (defn add-pair ((a :i64) (b :i64)) :i64 (+ a b))
            (add-pair 1 2)
            (add-pair 2 3)
            (load "loaded.lxs")
        )LXS", true, "(3 4 15)");
        expect("operator rebound while evaluating arguments, left before right", "console", R"LXS(
            (defn add-pair ((a :i64) (b :i64)) :i64 (+ a b))
            (add-pair 1 2)
            (add-pair 2 3)
            (def trace 0)
            (def selected (add-pair
                (do (set trace 1) (set + (fn (a b) (- a b))) 9)
                (do (set trace (* trace 10)) 4)))
            (list selected trace (add-pair 8 3))
        )LXS", true, "(5 10 5)");
        expect("console definition replaced after warmup", "console", R"LXS(
            (defn answer () :i64 4)
            (answer)
            (answer)
            (defn answer () :i64 10)
            (answer)
        )LXS", true, "10");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
