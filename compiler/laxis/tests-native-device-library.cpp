#include "native-pair-trace.hpp"
#include "port-files.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <vector>

// Run from the repository root, or pass the path to the checked-in device.lxs.
int main(int argc, char** argv) try {
    using namespace lisp;
    const auto require = [](bool ok, const char* message) {
        if (!ok) throw Error(message);
    };
    require(argc <= 2, "usage: tests-native-device-library [lib/device.lxs]");
    std::ifstream file(argc == 2 ? argv[1] : "lib/device.lxs", std::ios::binary);
    require(static_cast<bool>(file), "cannot open lib/device.lxs");
    const std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    require(!source.empty() && !file.bad(), "cannot read lib/device.lxs");
    const HostLoadSource original{source, "lib/device.lxs"};
    const auto no_deps = [](const std::string& path) -> HostLoadSource {
        throw Error("unexpected device fixture dependency: " + path);
    };

    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input, output);
    auto& env = NativePairTraceAccess::top_level(runtime);
    std::vector<List> requests;
    const auto txt = [](const char* value) { return Value(std::string(value)); };
    const auto i64 = [](std::int64_t value) { return Value(value); };

    // This provider only records calls and returns inert fixture data. It never
    // opens a device, sends anything, or uses Android platform services.
    runtime.set_device_provider([&](Runtime&, Environment&, const List& args) -> Value {
        requests.push_back(args);
        if (args == List{txt("capabilities")}) {
            return List{Value(List{txt("torch"), txt("available"), txt("primary fixture")}),
                        Value(List{txt("torch"), txt("disabled"), txt("duplicate fixture")}),
                        Value(List{txt("battery"), txt("disabled"), txt("other fixture")})};
        }
        if (args == List{txt("orientation")}) return Value(List{Value(-10.5)});
        return Value(args);
    });

    const auto artifact = laxis::aot::compile_file("<entry>", original, no_deps);
    laxis::aot::load_file(runtime, "<entry>", original, no_deps, artifact);
    require(requests.empty(), "compiling/loading device library contacted the provider");

    const auto call = [&](const char* name, const List& args = {}) {
        const auto value = env.get(name);
        const auto* binding = std::get_if<std::shared_ptr<Function>>(&value.data);
        if (!binding) throw Error(std::string(name) + " is not a function");
        const auto fn = resolve_replacement(*binding);
        if (!fn || !fn->native) throw Error(std::string(name) + " is not a native function");
        return NativePairTraceAccess::invoke_native_terminal(runtime, env, Symbol{name}, *fn, args);
    };
    const auto forwards = [&](const char* name, const List& args, const List& expected) {
        const auto prior = requests.size();
        if (call(name, args) != Value(expected) || requests.size() != prior + 1 ||
            requests.back() != expected)
            throw Error(std::string(name) + " did not forward its exact argument list once");
    };

    require(call("device-capability-status", {txt("torch")}) == txt("available"),
            "filter did not capture the requested name and take the first match");
    require(call("device-capability-status", {txt("battery")}) == txt("disabled"),
            "capability lookup returned the wrong record");
    require(call("device-capability-status", {txt("unknown")}) == txt("unavailable"),
            "capability lookup lost its absent fallback");
    require(call("device-available?", {txt("torch")}) == Value(true) &&
            call("device-available?", {txt("battery")}) == Value(false),
            "device-available? did not call its compiled sibling");
    require(call("device-capability-names") == Value(List{txt("time"), txt("torch"), txt("torch"), txt("battery")}),
            "map car lost capability names or provider order");
    require(call("device-compass") == Value(349.5), "compass did not normalize negative orientation");

    forwards("device-torch", {Value(false)}, {txt("torch"), Value(false)});
    forwards("device-notify", {txt("title"), txt("message")}, {txt("notify"), txt("title"), txt("message")});
    forwards("device-preview-click", {i64(12), i64(34)}, {txt("preview-input"), txt("click"), i64(12), i64(34)});
    forwards("device-usb-bulk", {txt("fixture"), i64(1), i64(2), txt("payload"), i64(3)},
             {txt("usb-bulk"), txt("fixture"), i64(1), i64(2), txt("payload"), i64(3)});
    forwards("device-bluetooth-exchange", {txt("peer"), txt("service"), txt("payload"), i64(7), i64(8)},
             {txt("bluetooth-exchange"), txt("peer"), txt("service"), txt("payload"), i64(7), i64(8)});

    forwards("device-usb-control", {txt("fixture"), i64(1), i64(2), i64(3), i64(4), txt("payload")},
             {txt("usb-control"), txt("fixture"), i64(1), i64(2), i64(3), i64(4), txt("payload")});

    const auto prior = requests.size();
    runtime.begin_validation(1000);
    std::string native_refusal, direct_refusal;
    try {
        (void)call("device-torch", {Value(true)});
    } catch (const Error& e) {
        native_refusal=e.what();
    }
    try {
        (void)runtime.eval(read_one(R"LAXIS((device-call "torch" true))LAXIS"));
    } catch (const Error& e) {
        direct_refusal=e.what();
    }
    runtime.end_validation();
    require(native_refusal.find("native execution unavailable in isolated or compile-time evaluation")!=std::string::npos
            && direct_refusal.find("device access unavailable during isolated or compile-time execution")!=std::string::npos
            && requests.size()==prior,"device validation did not reject both paths before provider invocation");

    std::cout << "PASS: native device library capability lookup, sibling calls, argument forwarding, and validation guard\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
