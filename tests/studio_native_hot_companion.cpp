// Whole unchanged Studio native smoke test. All workspace writes are disposable.
#include "ide_host.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "native-pair-trace.hpp"
namespace lisp {
struct NativeStudioModuleTestAccess {
    static std::shared_ptr<Function> lookup(IdeHost& host,const std::string& name) {
        auto& root=NativePairTraceAccess::top_level(*host.ide_);
        const auto fn=std::get<std::shared_ptr<Function>>(root.get(name).data);
        if (!fn || !fn->native) throw Error("module fixture expected a native function: "+name);
        return fn;
    }
    static Value call(IdeHost& host,const std::string& name,int64_t a,int64_t b) {
        auto& root=NativePairTraceAccess::top_level(*host.ide_);
        const auto fn=resolve_replacement(lookup(host,name));
        return NativePairTraceAccess::invoke_native_terminal(*host.ide_,root,Symbol{name},*fn,{a,b});
    }
};
}
int main(int argc,char** argv) try {
    using namespace lisp;
    using namespace std::string_literals;
    namespace fs=std::filesystem;
    if (argc!=5) throw Error("pass original Studio source, checked image, library directory, fresh workspace");
    const auto read=[](const fs::path& path) {
        std::ifstream input(path,std::ios::binary);
        if (!input) throw Error("cannot read "+path.string());
        return std::string(std::istreambuf_iterator<char>{input},{});
    };
    const auto write=[](const fs::path& path,const std::string& data) {
        fs::create_directories(path.parent_path());
        if (!std::ofstream(path,std::ios::binary).write(data.data(),static_cast<std::streamsize>(data.size())))
            throw Error("cannot write fixture "+path.string());
    };
    const auto source=read(argv[1]), image=read(argv[2]);
    const auto root=fs::path(argv[4]);
    if (fs::exists(root)) throw Error("workspace already exists");
    for (const auto* name:{"alien-git","math","sequence","editor","ui","bytecode"}) {
        const auto file=std::string(name)+".lxs";
        write(root/"src/lib"/file,read(fs::path(argv[3])/file));
    }
    std::vector<std::string> progress;
    std::cerr << "Opening the verified full Studio image\n";
    IdeHost studio(root,source,{},[&](const std::string& x){progress.push_back(x);},{},image);
    std::cerr << "Dispatching the real Studio initialization\n";
    const auto initial=studio.dispatch("init","legacy","");
    if (!is_list(initial) || list(initial).size()<5 || !is_list(list(initial)[1]))
        throw Error("initial native view has an invalid shape");
    if (fs::exists(root/"ide/.laxis-last-condition.lisp"))
        throw Error(read(root/"ide/.laxis-last-condition.lisp"));
    std::cerr << "PASS: unchanged Studio cold-load and initialization\n";
    const auto module="src/lib/math.lxs"s;
    const auto installed=root/module;
    const auto saved=root/"ide/modules/math.lxs";
    const auto original=read(installed);
    const auto replace=[](std::string& bytes,const std::string& old,const std::string& next) {
        const auto p=bytes.find(old);
        if (p==std::string::npos) throw Error("missing original module fixture function");
        bytes.replace(p,old.size(),next);
    };
    const auto check_result=[&](const Value& result,bool success,int64_t count) {
        const auto fields=list(result);
        if (fields.size()!=3 || fields[0]!=Value(success) || fields[2]!=Value(count))
            throw Error("unexpected native module result: "+repr(result));
    };
    const auto min_owner=NativeStudioModuleTestAccess::lookup(studio,"min");
    const auto max_owner=NativeStudioModuleTestAccess::lookup(studio,"max");
    const auto editor=NativeStudioModuleTestAccess::lookup(studio,"editor-history-find");
    const auto editor_code=resolve_replacement(editor);
    const auto check_values=[&](int64_t min,int64_t max) {
        if (NativeStudioModuleTestAccess::call(studio,"min",9,4)!=Value(min) ||
            NativeStudioModuleTestAccess::call(studio,"max",9,4)!=Value(max) ||
            NativeStudioModuleTestAccess::lookup(studio,"min")!=min_owner ||
            NativeStudioModuleTestAccess::lookup(studio,"max")!=max_owner ||
            NativeStudioModuleTestAccess::lookup(studio,"editor-history-find")!=editor ||
            resolve_replacement(editor)!=editor_code)
            throw Error("native module reload changed an unrelated code owner or an unexpected result");
    };
    const auto old_min="(defn min (a b) (if (< b a) b a))"s;
    const auto old_max="(defn max (a b) (if (> b a) b a))"s;
    const auto new_min="(defn min (a b) (+ a b))"s;
    const auto new_max="(defn max (a b) (- a b))"s;
    check_values(4,9);
    auto revised=original;
    replace(revised,old_min,new_min);
    replace(revised,old_max,new_max);
    write(saved,revised);
    check_result(studio.reload_native_companion(module),true,2);
    check_values(13,5);
    auto bad=revised;
    replace(bad,new_min,"(defn min (a b) (- a b))");
    replace(bad,new_max,"(defn max (a) (+ a 1))");
    write(saved,bad);
    check_result(studio.reload_native_companion(module),false,0);
    check_values(13,5);
    check_result(studio.reload_native_companion("src/lib/unloaded.lxs"),false,0);
    check_values(13,5);
    check_result(studio.reload_native_companion(module,true),true,2);
    check_values(4,9);
    if (read(saved)!=bad || read(installed)!=original)
        throw Error("native module operation changed the independent draft or shipped starter file");
    std::cout << "PASS: actual Studio math companion replaced two native functions atomically, rejected a bad revision, preserved the editor companion, and rolled back\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
