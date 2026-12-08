#include "port-files.hpp"
#include "native-pair-bindings.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
void require(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}

template<class Action>
void rejects(Action action,std::string_view expected) {
    try { action(); }
    catch (const std::exception& e) {
        require(std::string_view(e.what()).find(expected)!=std::string_view::npos,e.what());
        return;
    }
    throw std::runtime_error("expected rejection");
}
}

int main(int argc,char** argv) try {
    using namespace lisp;
    require(argc==2,"pass the original Android studio.lxs");
    std::ifstream input(argv[1],std::ios::binary);
    require(bool(input),"cannot open the Studio source");
    const std::string source(std::istreambuf_iterator<char>{input},{});
    std::istringstream physical(source);
    Reader studio(physical,argv[1]);
    const std::string path="src/lib/assistant.lxs";
    Value seed;
    std::string predicate, expression, original_form;
    while (const auto form=studio.next()) {
        if (!is_list(*form)) continue;
        const auto conditional=list(*form);
        require(form->origin && form->origin->column==1,"unexpected Studio form column");
        const auto end=static_cast<std::size_t>(physical.tellg());
        auto begin=static_cast<std::size_t>(0);
        for (std::size_t line=1;line<form->origin->line;++line) {
            begin=source.find('\n',begin);
            require(begin!=std::string::npos,"missing physical source line");
            ++begin;
        }
        if (conditional.size()==4 && conditional[0]==Value(Symbol{"defn"}) &&
            conditional[1]==Value(Symbol{"member?"}))
            predicate=source.substr(begin,end-begin);
        if (conditional.size()!=4 || conditional[0]!=Value(Symbol{"if"}) || !is_list(conditional[3])) continue;
        const auto write=list(conditional[3]);
        if (write.size()==3 && write[0]==Value(Symbol{"host-write"}) && write[1]==Value(path)) {
            seed=write[2];
            original_form=source.substr(begin,end-begin);
            break;
        }
    }
    const auto* literal=std::get_if<Text>(&seed.data);
    require(!predicate.empty() && literal && literal->storage->size()==117862,"unexpected assistant seed text");
    const auto original=*literal->storage;
    expression=predicate+"\n"+original_form;
    const auto origin="seed-fixture.lxs";
    const auto resolve=[](const std::string&) -> HostLoadSource {
        throw Error("unexpected dependency");
    };
    const auto image=laxis::aot::compile_file("<entry>",{expression,origin},resolve);
    require(image.starts_with("LAXAOT2\n") && image.size()<128*1024,"unexpected seed image size");
    require(image.find(original_form)!=std::string::npos,"missing independent seed source field");

    std::istringstream input_stream;
    std::ostringstream output_stream;
    Runtime runtime(input_stream,output_stream);
    std::string stored, calls;
    unsigned writes=0;
    runtime.bind_host("host-files",native_pair::CheckedHostPrimitive{"host-files",
        [&](Runtime&,Environment&,const List& args)->Value {
            require(args.empty(),"wrong files arity");
            calls+='r';
            List files{std::string("src/lib/unrelated.lxs")};
            if (!stored.empty()) files.push_back(Value(path));
            return files;
        }});
    runtime.bind_host("host-write",native_pair::CheckedHostPrimitive{"host-write",
        [&](Runtime&,Environment&,const List& args)->Value {
            require(args.size()==2 && args[0]==Value(path),"wrong seed destination");
            stored=*std::get<Text>(args[1].data).storage;
            calls+='w';
            ++writes;
            return true;
        }});
    const auto load=[&](const std::string& source) {
        return laxis::aot::load_file(runtime,"<entry>",{source,origin},resolve,image);
    };
    require(load(expression)==Value(true) && calls=="rw" && writes==1 && stored==original,
            "first native load did not write the original seed bytes");
    stored="keep existing user edits";
    require(load(expression)==Value(Unit{}) && calls=="rwr" && writes==1 && stored=="keep existing user edits",
            "second native load did not preserve the existing seed");
    auto changed=expression;
    const auto payload=changed.find("defn ag-take");
    require(payload!=std::string::npos,"unexpected seed prefix");
    changed[payload]='x';
    rejects([&] { (void)load(changed); },"seed source differs");
    auto altered=image;
    altered.back()^=1;
    rejects([&] { (void)laxis::aot::load_file(runtime,"<entry>",{expression,origin},resolve,altered); },
            "seed code does not match");
    require(calls=="rwr","unverified seed caused an effect");

    const auto orphan=laxis::aot::compile_file("<entry>",{original_form,origin},resolve);
    rejects([&] { (void)laxis::aot::load_file(runtime,"<entry>",{original_form,origin},resolve,orphan); },
            "AOT member was not installed from this prepared set: member?");
    require(calls=="rwr","unowned membership predicate reached host effects");

    stored.clear();
    runtime.bind_host("host-write",[&](Runtime&,Environment&,const List&) -> Value {
        ++writes;
        return false;
    });
    rejects([&] { (void)load(expression); },"requires its original host-write binding");
    require(calls=="rwrr" && writes==1,"rebound host write was called");
    std::cout << "PASS: native verified conditional and all "<<original.size()<<" assistant seed bytes\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
