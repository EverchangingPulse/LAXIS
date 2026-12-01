#include <array>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <string_view>
extern "C" std::int64_t lisp_entry(std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t, std::int64_t);
int main(int argc, char** argv) {
    if (argc > 9) return 2;
    std::array<std::int64_t, 8> args{};
    for (int i = 1; i < argc; ++i) {
        std::string_view text(argv[i]);
        auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), args[i-1]);
        if (error != std::errc{} || end != text.data() + text.size()) return 2;
    }
    std::cout << lisp_entry(args[0],args[1],args[2],args[3],args[4],args[5],args[6],args[7]) << '\n';
}
