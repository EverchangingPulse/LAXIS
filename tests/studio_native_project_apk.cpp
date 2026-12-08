// ARM64 native Studio regression; checks export preparation, not APK packaging.
#include "ide_host.hpp"
#include "port-files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=3) throw Error("pass original studio.lxs and a new test workspace");
    std::ifstream input(argv[1]);
    if (!input) throw Error("cannot read original Studio");
    const auto studio=std::string(std::istreambuf_iterator<char>{input},{});
    auto source=R"LAXIS(
    (def fixture-mode "")
    (def project-prefix "projects/demo/")
    (def package-suffix "fix123")
    (def build-report "")
    (def build-entry "")
    (def build-action nil)
    (def build-calls 0)
    (def status "Ready")
    (def panel "Console")
    (defn ps-root ()
      (let ((path "projects/demo/demo.lxp")) (if (eq? path "") unit unit) path))
    (defn ps-plan (root)
      (let ((valid (not (eq? fixture-mode "invalid"))))
        (if valid unit unit)
        (if valid (list true (list (list root (list 'project (list 'entry
          (if (eq? fixture-mode "missing") "missing.lxs"
            (if (eq? fixture-mode "no-dispatch") "bad.lxs" "main.lxs")))))))
          (list false "Invalid fixture plan"))))
    (defn ps-build (path force)
      (let ((ok (not (eq? fixture-mode "build-fail"))))
        (set build-calls (+ build-calls 1))
        ok))
    (defn ps-all-sources (plan entry)
      (let ((files (list "projects/demo/lib.lxs"))) (if (null? plan) unit unit) files))
    (defn export-files ()
      (let ((files (list "projects/demo/include.lxd"))) (if (null? files) unit unit) files))
    )LAXIS"s;
    for (const auto* name:{"member?","ps-field","project-path","ps-source-bundle","ps-export-app","ps-project-apk"}) {
        const auto begin=studio.find("(defn "+std::string(name)+" ");
        const auto end=studio.find("\n(def",begin+1);
        if (begin==std::string::npos || end==std::string::npos)
            throw Error("missing original definition "+std::string(name));
        source+=studio.substr(begin,end-begin)+"\n";
    }
    source+=R"LAXIS(
    (defn dispatch (event argument edited)
      (set fixture-mode event)
      (set package-suffix (if (eq? event "bad-package") "bad" "fix123"))
      (set build-report "")
      (set build-entry "")
      (set build-action nil)
      (set build-calls 0)
      (set status "Ready")
      (set panel "Console")
      (ps-project-apk)
      (list panel status build-entry build-calls build-report build-action))
    )LAXIS";
    const auto deps=[](const std::string& path)->HostLoadSource {throw Error("unexpected dependency "+path);};
    const auto artifact=laxis::aot::compile_file("<entry>",{source,"ide/studio.lxs"},deps);
    const auto root=fs::path(argv[2]);
    if (fs::exists(root)) throw Error("workspace already exists");
    constexpr auto program="(defn dispatch (event argument edited) (+ base 2))";
    for (const auto* variant:{"stock","native"}) {
        const auto dir=root/variant/"projects/demo";
        fs::create_directories(dir);
        std::ofstream(dir/"lib.lxs")<<"(def base 40)";
        std::ofstream(dir/"main.lxs")<<program;
        std::ofstream(dir/"bad.lxs")<<"(+ 1 2)";
    }
    IdeHost original(root/"stock",source,{}, {},{});
    IdeHost native(root/"native",source,{}, {},{},artifact);
    for (const auto* event:{"invalid","missing","build-fail","bad-package","no-dispatch","ready"}) {
        const auto old=original.dispatch(event,"",""), now=native.dispatch(event,"","");
        if (old!=now) throw Error(std::string(event)+" APK preparation differs: "+repr(old)+" vs "+repr(now));
        const auto fields=list(now);
        const auto mode=std::string(event);
        const auto status=mode=="invalid" ? "Invalid fixture plan"s : mode=="missing" ? "Project entry missing"s : "Ready"s;
        const auto calls=std::int64_t(mode!="invalid" && mode!="missing");
        if (fields.at(1)!=Value(status) || fields.at(3)!=Value(calls))
            throw Error("APK entry/build gate differs: "+repr(now));
        if (mode=="bad-package" && fields.at(4)!=Value("Invalid APK package suffix"s))
            throw Error("invalid package was not rejected");
        if (mode=="ready") {
            if (fields[0]!=Value("Build"s) || fields[2]!=Value("projects/demo/main.lxs"s) ||
                fields[5]!=Value(List{"export-apk"s,"fix123"s,"(def base 40)\n"s+program,
                                      List{"projects/demo/include.lxd"s}}))
                throw Error("APK action does not contain original exact source payload: "+repr(now));
        } else if (fields[5]!=Value(Nil{})) throw Error("invalid request reached APK export action");
    }
    std::cout << "PASS: native original APK preparation gates build and validates exact source payload\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
