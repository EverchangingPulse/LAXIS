// Standalone host check. Include the VM implementation to access its private debug
// path without exporting a production test hook. Link against the static lisp_core.
#include "../src/bytecode_vm.cpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("pass the LAXIS library directory");
        lisp::Runtime runtime;
        for (const char* name : {"sequence.lxs", "bytecode.lxs"}) {
            const auto path = std::string(argv[1]) + "/" + name;
            std::ifstream source(path);
            if (!source) throw std::runtime_error("cannot open " + path);
            runtime.execute(source, path);
        }
        runtime.bind_host("test-debug-run", [](lisp::Runtime& rt, lisp::Environment& env, const lisp::List& args) {
            return lisp::BytecodeDebugAccess::run(rt, env, args.at(0), lisp::list(args.at(1)));
        });
        std::istringstream source(R"LAXIS(
(def definition '(defn debug-branch ((flag :bool) (x :i64)) :i64
  (if flag 42 (+ 10 x))))
(def origin (syntax-location (car (at definition 4))))
(defn is-branch (frame) (eq? (car frame) "<bytecode branch>"))
(def tracker-count 0)
(def tracked nil)
(def fresh (handler-bind ((error (fn (c) (set tracker-count (+ tracker-count 1)) (set tracked c))))
  (let ((+ (fn (a b) (error "debug failure"))))
    (try (test-debug-run definition '(false 0)) (catch error c c)))))
(assert-equal "debug failure" (ex-message fresh))
(assert-equal 1 tracker-count)
(assert-equal (condition-trace tracked) (condition-trace fresh))
(def branch-frames (filter is-branch (condition-trace fresh)))
(assert-equal 1 (length branch-frames))
(assert-equal (at origin 0) (at (car branch-frames) 1))
(assert-equal (at origin 1) (at (car branch-frames) 2))
(assert-equal (at origin 2) (at (car branch-frames) 3))
(assert-equal 42 (test-debug-run definition '(true 0)))
(assert-equal 12 (test-debug-run definition '(false 2)))

(def existing (try (throw (ex-info "outer" '(payload) (ex-info "cause" nil)))
                   (catch error c c)))
(defn rethrow-in-debug (condition)
  (handler-bind ((error (fn (c) (set tracker-count (+ tracker-count 1)))))
    (let ((+ (fn (a b) (throw condition))))
      (try (test-debug-run definition '(false 0)) (catch error c c)))))
(def repeated (rethrow-in-debug existing))
(assert-equal 2 tracker-count)
(assert-equal "outer" (ex-message repeated))
(assert-equal '(payload) (ex-data repeated))
(assert-equal "cause" (ex-message (ex-cause repeated)))
(assert-equal (ex-cause existing) (ex-cause repeated))
(assert-equal (condition-trace existing) (filter (fn (frame) (not (is-branch frame))) (condition-trace repeated)))
(assert-equal 1 (length (filter is-branch (condition-trace repeated))))
(assert-equal (condition-trace repeated) (condition-trace (rethrow-in-debug repeated)))
(assert-equal 3 tracker-count)
(def outside (try (/ 10 0) (catch error c c)))
(assert-equal 0 (length (filter is-branch (condition-trace outside))))
)LAXIS");
        runtime.execute(source, "g05_vm_debug.lxs");
        std::cout << "G05 private branch tracing checks passed\n";
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
