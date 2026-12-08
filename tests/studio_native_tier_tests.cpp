#include "ide_host.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <thread>

using namespace lisp;
namespace fs = std::filesystem;
static void check(bool result,const char* message) {
    if (!result) throw Error(message);
}
static std::string source(const char* op,const char* unrelated) {
    return std::string("(def marker ") + unrelated + R"()
(defn studio-calc ((x :i64) (y :i64)) :i64 ()" + op + R"( x y))
(defn ide-live-restore (state)
 (list true nil nil state false "" "" "" nil nil true))
(defn dispatch (event argument buffer)
 (cond
  ((eq? event "stage") (host-stage-ide argument buffer))
  ((eq? event "value") (studio-calc 7 3))
  (else marker)))
)";
}
int main() {
#if defined(LAXIS_PORT_AOT) && defined(__aarch64__)
    using namespace std::chrono;
    auto root=fs::temp_directory_path()/("studio-native-"+std::to_string(steady_clock::now().time_since_epoch().count()));
    struct Cleanup{fs::path p;~Cleanup(){std::error_code e;fs::remove_all(p,e);}} cleanup{root};
    try {
        IdeHost host(root,source("+","1"));
        auto send=[&](const char* event,const std::string& data=""){return repr(host.dispatch(event,data,"unsaved"));};
        auto wait_for_native=[&](const char* expected) {
            const auto deadline=steady_clock::now()+seconds(60);
            const auto initial=host.studio_native_hits();
            do {
                check(send("value")==expected,"native/bytecode result mismatch");
                if(host.studio_native_hits()>initial) return;
                std::this_thread::sleep_for(milliseconds(50));
            } while (steady_clock::now()<deadline);
            throw Error("the verified compiler did not activate an ARM64 leaf");
        };
        wait_for_native("10");
        auto hits=host.studio_native_hits();
        check(send("stage",source("+","2")).starts_with("(true "),"unrelated edit rejected");
        check(send("marker")=="2","unrelated edit did not activate");
        // The reused artifact is already available. No compiler catch-up wait.
        check(send("value")=="10" && host.studio_native_hits()>hits,"unchanged native definition was not reused");
        check(send("stage",source("*","3")).starts_with("(true "),"native definition edit rejected");
        check(send("value")=="21","new definition ran earlier machine code");
        wait_for_native("21");
        check(send("stage","(def broken (").starts_with("(false "),"invalid candidate accepted");
        hits=host.studio_native_hits();
        check(send("value")=="21" && host.studio_native_hits()>hits,"failed edit detached live machine code");
        std::cout<<"PASS Studio AOT leaf activation, bytecode hand-off, reuse, and rejected revision\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
#else
    std::cout<<"SKIP: verified LAXIS compiler on ARM64 required\n";
    return 77;
#endif
}
