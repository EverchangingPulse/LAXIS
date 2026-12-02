#include "lisp.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

int main() {
    try {
        std::istringstream input;
        std::ostringstream output;
        lisp::Runtime runtime(input, output);
        runtime.eval(lisp::read_one("(def perf-list (range 10000))"));
        auto benchmark = [&](const char* label, const char* expression, const char* expected) {
            auto form = lisp::read_one(expression);
            std::vector<double> samples;
            for (int repeat = 0; repeat < 5; ++repeat) {
                auto start = std::chrono::steady_clock::now();
                lisp::Value result;
                for (int i = 0; i < 400; ++i) result = runtime.eval(form);
                auto stop = std::chrono::steady_clock::now();
                if (lisp::repr(result) != expected) throw lisp::Error("benchmark result mismatch");
                samples.push_back(std::chrono::duration<double, std::milli>(stop - start).count());
            }
            std::sort(samples.begin(), samples.end());
            std::cout << label << ": median " << std::fixed << std::setprecision(3) << samples[2]
                      << " ms for 400 calls; result " << expected << '\n';
        };
        benchmark("length", "(length perf-list)", "10000");
        benchmark("at-first", "(at perf-list 0)", "0");
        benchmark("at-last", "(at perf-list 9999)", "9999");
        return 0;
    } catch (const std::exception& e) {std::cerr << e.what() << '\n';return 1;}
}
