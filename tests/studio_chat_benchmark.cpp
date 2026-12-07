#include "ide_host.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sys/resource.h>
#include <vector>

using Clock = std::chrono::steady_clock;

long peakResidentKiB() {
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) != 0) throw lisp::Error("cannot read process memory usage");
    return usage.ru_maxrss; // Linux reports KiB.
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    auto root = std::filesystem::temp_directory_path() /
        ("laxis-chat-benchmark-" + std::to_string(Clock::now().time_since_epoch().count()));
    try {
        std::ifstream input(std::filesystem::path(argv[1]) / "android/app/src/main/assets/studio.lisp");
        std::string studio{std::istreambuf_iterator<char>(input), {}};
        if (studio.empty()) throw lisp::Error("missing Studio source");
        lisp::IdeHost host(root, studio);
        const std::string buffer = "(+ 20 22)";
        auto dispatch = [&](const std::string& event, const std::string& argument) {
            return lisp::IdeHost::json(host.dispatch(event, argument, buffer));
        };
        dispatch("init", "legacy");
        dispatch("show-chat", "");
        dispatch("chat-models-result", "((\"Benchmark Model\" \"benchmark-model\"))");
        dispatch("chat-model-selected", "benchmark-model");
        if (dispatch("chat-prompt", "Explain the expression").find("chat-send") == std::string::npos)
            throw lisp::Error("chat prompt did not produce the send action");
        auto initialPeak = peakResidentKiB();
        std::vector<double> milliseconds;
        std::string expected;
        for (int index = 0; index < 32; ++index) {
            auto chunk = "Streamed response chunk " + std::to_string(index) + ". ";
            expected += chunk;
            auto start = Clock::now();
            auto view = dispatch("chat-delta", chunk);
            auto end = Clock::now();
            if (view.find(expected) == std::string::npos) throw lisp::Error("streamed transcript mismatch");
            milliseconds.push_back(std::chrono::duration<double, std::milli>(end - start).count());
        }
        auto streamingPeak = peakResidentKiB();
        if (dispatch("chat-answer", expected).find(expected) == std::string::npos)
            throw lisp::Error("completed chat answer missing");
        std::sort(milliseconds.begin(), milliseconds.end());
        std::cout << "Host Studio chat delta dispatch and JSON, 32 chunks: median "
                  << (milliseconds[15] + milliseconds[16]) / 2 << " ms, p95 " << milliseconds[30]
                  << " ms, maximum " << milliseconds.back() << " ms\n"
                  << "Linux process peak RSS through prompt " << initialPeak
                  << " KiB, through final delta " << streamingPeak << " KiB\n";
        std::filesystem::remove_all(root);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        std::filesystem::remove_all(root);
        return 1;
    }
}
