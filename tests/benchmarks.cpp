#include "compact_vm_test_access.hpp"
#include "lisp.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>
#if defined(__linux__)
#include <sys/resource.h>
#endif

namespace {
using Clock = std::chrono::steady_clock;
void benchmark(lisp::Runtime& rt, const std::string& label, const std::string& source,
               const std::string& expected, unsigned repetitions = 3) {
    const auto form = lisp::read_one(source);
    std::vector<double> samples;
    for (unsigned i = 0; i < repetitions; ++i) {
        auto start = Clock::now();
        auto result = rt.eval(form);
        auto end = Clock::now();
        if (lisp::repr(result) != expected) throw lisp::Error("benchmark result mismatch: " + label);
        samples.push_back(std::chrono::duration<double, std::milli>(end - start).count());
    }
    std::sort(samples.begin(), samples.end());
    auto stats = rt.eval(lisp::read_one("(parallel-stats)"));
    std::cout << label << ": median " << std::fixed << std::setprecision(3)
              << samples[samples.size() / 2] << " ms; min " << samples.front()
              << " ms; max " << samples.back() << " ms; result " << expected
              << "; worker stats " << lisp::repr(stats) << '\n';
}
void benchmark_cyclic_objects(lisp::Runtime& rt) {
    rt.eval(lisp::read_one("(defclass BenchmarkNode () (next))"));
    rt.eval(lisp::read_one("(def benchmark-roots nil)"));
    const auto collect = lisp::read_one("(collect)");
    const auto allocate = lisp::read_one(R"(
        (let ((i 0))
            (loop (< i 1000)
                (let ((node (new BenchmarkNode)))
                    (set-slot node 'next node)
                    (set benchmark-roots (cons node benchmark-roots)))
                (set i (+ i 1))))
    )");
    const auto release = lisp::read_one("(set benchmark-roots nil)");
    rt.eval(collect);
    const auto baseline = rt.object_count();
    std::vector<double> allocationTimes, collectionTimes;
    for (unsigned sample = 0; sample < 9; ++sample) {
        auto start = Clock::now();
        rt.eval(allocate);
        auto allocated = Clock::now();
        if (rt.object_count() != baseline + 1000) throw lisp::Error("rooted benchmark object count mismatch");
        rt.eval(release);
        auto released = Clock::now();
        rt.eval(collect);
        auto collected = Clock::now();
        if (rt.object_count() != baseline) throw lisp::Error("cyclic benchmark objects survived collection");
        allocationTimes.push_back(std::chrono::duration<double, std::milli>(allocated - start).count());
        collectionTimes.push_back(std::chrono::duration<double, std::milli>(collected - released).count());
    }
    std::sort(allocationTimes.begin(), allocationTimes.end());
    std::sort(collectionTimes.begin(), collectionTimes.end());
    std::cout << "Create and root 1000 self-cycles: median " << allocationTimes[4]
              << " ms; explicit collection after dropping roots: median " << collectionTimes[4]
              << " ms, maximum " << collectionTimes.back() << " ms across nine collections\n";
}

}
int main() {
    try {
        std::istringstream input;
        std::ostringstream output;
        const auto init_start = Clock::now();
        lisp::Runtime rt(input, output);
        const auto init_end = Clock::now();
        std::cout << "Runtime initialization: " << std::chrono::duration<double, std::milli>(init_end - init_start).count() << " ms\n";
        std::ifstream algorithms(LISP_EXAMPLE_DIR "/parallel.lisp");
        if (!algorithms) throw lisp::Error("missing algorithm fixtures");
        rt.execute(algorithms);
        std::ifstream sequence(LISP_LIBRARY_DIR "/sequence.lisp");
        if (!sequence) throw lisp::Error("missing sequence library");
        rt.execute(sequence);
        auto limit = [&](unsigned n) { rt.eval(lisp::read_one("(parallel-limit " + std::to_string(n) + ")")); };
        std::cout << "Reported logical CPUs: " << std::thread::hardware_concurrency() << '\n';
        std::cout << "Three measurements per case; wall-clock median; worker stats = (limit peak-active-slots spawned-threads).\n";
        rt.eval(lisp::read_one("(def copy-benchmark-input (range 20000))"));
        benchmark(rt, "Reverse 20000 elements", "(car (reverse copy-benchmark-input))", "19999", 9);
        benchmark(rt, "Append two 20000-element lists", "(length (append copy-benchmark-input copy-benchmark-input))", "40000", 9);
        rt.eval(lisp::read_one("(defsymbol benchmark-marker 1)"));
        rt.eval(lisp::read_one("(def benchmark-outer 42)"));
        for (int depth : {0, 8, 32}) {
            std::string reads;
            for (int i = 0; i < 64; ++i) reads += " benchmark-outer";
            std::string workload = "(let ((i 0)) (loop (< i 2500)" + reads + " (set i (+ i 1))) benchmark-outer)";
            for (int i = 0; i < depth; ++i) workload = "(let ((local 0)) " + workload + ")";
            benchmark(rt, "Outer lexical reads, nested frames=" + std::to_string(depth), workload, "42");
        }
        rt.eval(lisp::read_one("(defn benchmark-select-middle (a b c) b)"));
        benchmark(rt, "Interpreted three-argument projection over 20000 values",
                  "(reduce + (map benchmark-select-middle copy-benchmark-input copy-benchmark-input copy-benchmark-input) 0)",
                  "199990000", 9);
        benchmark_cyclic_objects(rt);
        for (auto workers : {1u, 2u}) {
            limit(workers);
            benchmark(rt, "Two isolated additions, worker limit=" + std::to_string(workers),
                      "(parallel (+ 1 2) (+ 3 4))", "(3 7)", 9);
        }
        limit(1);
        benchmark(rt, "Fibonacci ordinary recursion n=26", "(fib-naive 26)", "121393");
        benchmark(rt, "Fibonacci tail recursion n=92", "(fib-tail 92 0 1)", "7540113804746346429");
        benchmark(rt, "Fibonacci fast doubling n=92", "(fib-pair 92)", "(7540113804746346429 -6246583658587674878)");
        benchmark(rt, "Range statistics sequential", "(range-stats 1 200000 0 0)", "(20000100000 200000)");
        rt.eval(lisp::read_one("(def performance-input (map (fn (x) 17) (range 128)))"));
        benchmark(rt, "Map Fibonacci sequential", "(reduce + (map fib-naive performance-input) 0)", "204416");
        limit(4);
        benchmark(rt, "Map Fibonacci parallel, limit=4", "(reduce + (parallel-map fib-naive performance-input) 0)", "204416");
        std::ifstream bytecode(LISP_LIBRARY_DIR "/bytecode.lxs");
        if (!bytecode) throw lisp::Error("missing bytecode library");
        rt.execute(bytecode);
        rt.eval(lisp::read_one("(defn performance-branches ((x :i64) (y :i64)) :i64 (+ (if (< x 0) (+ x 2) (* x 3)) (if (= y 0) 7 (/ 100 y))))"));
        lisp::CompactVmTestAccess::enable(rt);
        rt.eval(lisp::read_one("(def performance-vm (bytecode-vm-compile '(true ((x :i64) (y :i64)) :i64 ((argument 0) (push 0) (binary <) (branch ((argument 0) (push 2) (binary +)) ((argument 0) (push 3) (binary *))) (argument 1) (push 0) (binary =) (branch ((push 7)) ((push 100) (argument 1) (binary /))) (binary +)))))"));
        benchmark(rt, "Interpreted branches 400 calls", "(let ((i 0) (v 0)) (loop (< i 400) (set v (performance-branches 2 10)) (set i (+ i 1))) v)", "16");
        benchmark(rt, "Compact bytecode 400 calls", "(let ((i 0) (v 0)) (loop (< i 400) (set v (bytecode-vm-run performance-vm '(2 10))) (set i (+ i 1))) v)", "16");
        for (auto workers : {1u, 2u, 4u}) {
            limit(workers);
            benchmark(rt, "Fibonacci divide-and-conquer workers=" + std::to_string(workers), "(fib-par 26 22)", "121393");
            limit(workers);
            benchmark(rt, "Range statistics divide-and-conquer workers=" + std::to_string(workers), "(divide-stats 1 200000 12500)", "(20000100000 200000)");
        }
#if defined(__linux__)
        struct rusage usage{};
        if (getrusage(RUSAGE_SELF, &usage) == 0)
            std::cout << "Process peak resident memory: " << usage.ru_maxrss << " KiB\n";
#endif
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
