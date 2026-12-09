#include "port-files.hpp"
#include "ide_host.hpp"
#include <filesystem>
#include <fstream>
#include <chrono>
#include <iostream>
#include <sstream>

int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace laxis::aot;
    auto require=[](bool pass,const char* why){if(!pass)throw Error(why);};
    auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected dependency");};
    const HostLoadSource original{"(defn answer () :i64 42)\n","src/answer.lxs"};
    const HostLoadSource changed{"(defn answer () :i64 43)\n","src/answer.lxs"};
    VerifiedCompileCache cache;
    auto first=cache.build("project:Debug","<entry>",original,no_deps);
    require(!first.reused && first.artifact.starts_with("LAXAOT"),"first build did not emit native code");
    auto same=cache.build("project:Debug","<entry>",original,no_deps);
    require(same.reused && same.artifact==first.artifact,"identical unit was rebuilt");
    require(!cache.build("project:Debug","<entry>",original,no_deps,true).reused,"forced build was reused");
    require(!cache.build("project:Release","<entry>",original,no_deps).reused,"profiles shared a cache entry");
    require(cache.build("project:Debug","<entry>",original,no_deps).reused,"other profile evicted active result");
    auto edited=cache.build("project:Debug","<entry>",changed,no_deps);
    require(!edited.reused && edited.artifact!=first.artifact,"a changed source used stale code");
    std::istringstream input;
    std::ostringstream output;
    Runtime runtime(input,output);
    bool rejected=false;
    try{(void)load_file(runtime,"<entry>",changed,no_deps,first.artifact);}
    catch(const Error&){rejected=true;}
    require(rejected,"loader accepted old code for changed source");
    (void)load_file(runtime,"<entry>",changed,no_deps,edited.artifact);
    require(runtime.eval(read_one("(answer)"))==Value(std::int64_t(43)),"new artifact returned old answer");

    rejected=false;
    try{(void)cache.build("project:Debug","<entry>",{"(","src/answer.lxs"},no_deps);}
    catch(const Error&){rejected=true;}
    require(rejected,"malformed source was accepted");
    require(cache.build("project:Debug","<entry>",changed,no_deps).reused,
            "a rejected source destroyed the previously successful artifact");

    std::string dep="(defn helper () :i64 12)\n";
    const auto resolve=[&](const std::string& path)->HostLoadSource {
        require(path=="src/lib/ui.lxs","unexpected dependency path");return {dep,path};
    };
    const HostLoadSource with_dep{"(load \"src/lib/ui.lxs\")\n(defn answer () :i64 17)\n","src/answer.lxs"};
    require(!cache.build("closure","<entry>",with_dep,resolve).reused,"first dependency build reused");
    require(cache.build("closure","<entry>",with_dep,resolve).reused,"unchanged dependency graph was rebuilt");
    dep="(defn helper () :i64 13)\n";
    require(!cache.build("closure","<entry>",with_dep,resolve).reused,"dependency change failed to invalidate");
    require(!cache.build("project:Debug","<entry>",{changed.bytes,"src/moved.lxs"},no_deps).reused,
            "source origin changed without invalidating artifact");
    if(argc==2) {
        namespace fs=std::filesystem;
        const auto root=fs::path(argv[1]);
        require(fs::create_directory(root),"workspace must be new");
        const auto put=[](const fs::path& path,const std::string& value) {
            std::ofstream out(path,std::ios::binary|std::ios::trunc);
            if(!out.write(value.data(),value.size()))throw Error("fixture write failed");
        };
        const auto get=[](const fs::path& path) {
            std::ifstream in(path,std::ios::binary);
            if(!in)throw Error("fixture read failed");
            return std::string(std::istreambuf_iterator<char>{in},{});
        };
        put(root/"answer.lxs",original.bytes);
        IdeHost studio(root,R"LAXIS(
        (defn dispatch (event argument edited)
            (if (eq? event "compile") (compile-file argument) (do (load argument) (answer))))
        )LAXIS");
        const auto artifact=root/"answer.lxc";
        require(studio.dispatch("compile","answer.lxs","")==Value(std::string("answer.lxc")),"Studio failed to compile");
        const auto exact=get(artifact);
        fs::last_write_time(artifact,fs::last_write_time(artifact)-std::chrono::hours(24));
        const auto untouched=fs::last_write_time(artifact);
        (void)studio.dispatch("compile","answer.lxs","");
        require(fs::last_write_time(artifact)==untouched,"Studio rewrote an identical cached result");
        auto altered=exact;
        altered.back()^=1;
        put(artifact,altered);
        (void)studio.dispatch("compile","answer.lxs","");
        require(get(artifact)==exact,"Studio did not repair changed artifact bytes");
        put(root/"answer.lxs",changed.bytes);
        (void)studio.dispatch("compile","answer.lxs","");
        require(studio.dispatch("load","answer.lxc","")==Value(std::int64_t(43)),
                "Studio loaded stale or non-executable code after an edit");
        std::cout<<"PASS: Studio compile-file kept unchanged output, repaired altered disk bytes, and loaded newly compiled code\n";
    }
    std::cout<<"PASS: native executable cache, forced build, profile isolation, closure invalidation, stale rejection, and execution\n";
} catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
