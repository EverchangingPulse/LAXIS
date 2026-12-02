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
        limit(1);
        benchmark(rt, "Fibonacci ordinary recursion n=26", "(fib-naive 26)", "121393");
        benchmark(rt, "Fibonacci tail recursion n=92", "(fib-tail 92 0 1)", "7540113804746346429");
        benchmark(rt, "Fibonacci fast doubling n=92", "(fib-pair 92)", "(7540113804746346429 -6246583658587674878)");
        benchmark(rt, "Range statistics sequential", "(range-stats 1 200000 0 0)", "(20000100000 200000)");
        rt.eval(lisp::read_one("(def performance-input (map (fn (x) 17) (range 128)))"));
        benchmark(rt, "Map Fibonacci sequential", "(reduce + (map fib-naive performance-input) 0)", "204416");
        limit(4);
        benchmark(rt, "Map Fibonacci parallel, limit=4", "(reduce + (parallel-map fib-naive performance-input) 0)", "204416");
        std::ifstream bytecode(LISP_LIBRARY_DIR "/bytecode.lisp");
        if (!bytecode) throw lisp::Error("missing bytecode library");
        rt.execute(bytecode);
        rt.eval(lisp::read_one("(def performance-code (bytecode-compile '(defn branches ((x :i64) (y :i64)) :i64 (+ (if (< x 0) (+ x 2) (* x 3)) (if (= y 0) 7 (/ 100 y))))))"));
        rt.eval(lisp::read_one("(def performance-vm (bytecode-vm-compile performance-code))"));
        benchmark(rt, "Lisp bytecode 400 calls", "(let ((i 0) (v 0)) (loop (< i 400) (set v (bytecode-run performance-code '(2 10))) (set i (+ i 1))) v)", "16");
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
