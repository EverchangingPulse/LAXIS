#include "ide_host.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace lisp;
namespace fs = std::filesystem;
static void check(bool result, const char* message) {
    if (!result) throw Error(message);
}
static std::string model(const char* body) {
    return std::string(R"(
(def saved-plus +)
(defn calc (x y) )") + body + R"()
(defn magnitude (x) (if (< x 0) (- 0 x) x))
(defn ide-live-restore (state)
 (list true nil nil state false "" "" "" nil nil true))
(defn dispatch (event argument buffer)
 (cond
  ((eq? event "stage") (host-stage-ide argument buffer))
  ((eq? event "value") (calc 7 3))
  ((eq? event "float") (calc 7.5 3))
  ((eq? event "overflow") (calc 9223372036854775807 1))
  ((eq? event "abs") (magnitude -19))
  ((eq? event "rebind") (set + (fn (x y) 777)))
  ((eq? event "restore") (set + saved-plus))
  ((eq? event "timing")
    (let ((i 0) (sum 0))
      (loop (< i 20000)
        (set sum (saved-plus sum (magnitude -19)))
        (set i (saved-plus i 1)))
      sum))
  (else 0)))
)";
}
static std::string read(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    check(bool(in),"cannot open the bundled Studio fixture");
    return {std::istreambuf_iterator<char>(in), {}};
}
int main(int argc, char** argv) {
    auto root = fs::temp_directory_path() / ("studio-bytecode-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup { fs::path root; ~Cleanup(){std::error_code e;fs::remove_all(root,e);} } cleanup{root};
    try {
        IdeHost studio(root/"jit",model("(+ x y)"));
        IdeHost plain(root/"reference",model("(+ x y)"),{},{},{},false);
        auto send=[](IdeHost& host,const char* event,const std::string& data="") {
            return repr(host.dispatch(event,data,"unsaved"));
        };
        check(studio.studio_bytecode_functions()==2,"shared compiler did not produce both Studio functions");
        check(send(studio,"value")=="10" && studio.studio_bytecode_hits()==1,"nested call did not execute bytecode");
        check(send(studio,"abs")=="19" && studio.studio_bytecode_hits()==2,"branch bytecode did not execute");
        check(send(studio,"float")==send(plain,"float"),"untyped float behavior changed");
        check(send(studio,"overflow")==send(plain,"overflow"),"overflow behavior changed");
        check(studio.studio_bytecode_hits()==2,"a float or overflow entered fast path");
        studio.dispatch("rebind","","");
        check(send(studio,"value")=="777" && studio.studio_bytecode_hits()==2,"rebound primitive not honored");
        studio.dispatch("restore","","");
        check(send(studio,"value")=="10","restored primitive not honored");
        check(send(studio,"stage","(def broken (").starts_with("(false "),"invalid edit accepted");
        check(send(studio,"value")=="10" && studio.studio_bytecode_hits()==4,"failed edit invalidated live revision");
        check(send(studio,"stage",model("(* x y)")).starts_with("(true "),"valid edit rejected");
        check(studio.studio_bytecode_hits()==0,"old revision cache survived hot swap");
        check(send(studio,"value")=="21" && studio.studio_bytecode_hits()==1,"edited function used stale bytecode");
        check(send(studio,"stage",model("(/ x y)")).starts_with("(true "),"unsupported edit rejected");
        check(send(studio,"value")=="2" && studio.studio_bytecode_hits()==0,"unsupported edit did not interpret");
        auto benchmark=[&](IdeHost& host) {
            auto start=std::chrono::steady_clock::now();
            check(send(host,"timing")=="380000","benchmark result mismatch");
            return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        };
        auto baseline=benchmark(plain);
        auto fast=benchmark(studio);
        check(studio.studio_bytecode_hits()==20000,"benchmark did not execute the VM on each call");
        std::cout << "PASS Studio VM execution, parity, rebinding, rollback, patch, fallback and reuse\n"
                  << "Targeted dispatch: interpreted " << baseline << " ms; bytecode " << fast << " ms\n";
        if (argc==3) {
            const auto code=read(argv[1]);
            auto assets=[&](Runtime&, Environment&, const List& args)->Value {
                check(args.size()==2 && repr(args[0])=="\"studio-wiki-data\"","unexpected Wiki asset request");
                const auto& id=*std::get<Text>(args[1].data).storage;
                check(id=="wiki-entries" || id=="wiki-terms" || id=="wiki-learning","unknown Wiki asset ID");
                return read(fs::path(argv[2])/(id+".lxd"));
            };
            IdeHost real(root/"studio",code,{},{},assets);
            IdeHost reference(root/"studio-reference",code,{},{},assets,false);
            const auto dimensions="(393 800 \"APK test\")";
            check(send(real,"init",dimensions)==send(reference,"init",dimensions),"Studio startup model changed");
            check(send(real,"wiki-search","quick-start").find("First Steps")!=std::string::npos ||
                  send(real,"wiki-search","quick-start").find("Quick Start")!=std::string::npos,"Wiki did not open");
            send(reference,"wiki-search","quick-start");
            const auto sample="(1000 0 0 1200 1000 393 800 10 5 100 5 5 5 110 5)";
            auto hits=real.studio_bytecode_hits();
            check(send(real,"wiki-article-frame",sample)==send(reference,"wiki-article-frame",sample),
                  "real Wiki gesture changed results");
            check(real.studio_bytecode_hits()>hits,"bundled Studio gesture did not use bytecode");
            std::cout << "PASS bundled Studio startup and live Wiki gesture parity ("
                      << real.studio_bytecode_hits()-hits << " VM calls on one frame)\n";
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
