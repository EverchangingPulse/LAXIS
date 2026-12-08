#include "port-files.hpp"
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

using namespace lisp;
namespace {
void require(bool ok,const char* message) {
    if (!ok) throw Error(message);
}
constexpr auto query=R"LAXIS((try (apply ftp-get-text ftp-fixture-input)
    (catch error c (list (condition-type c) (ex-message c) (ex-cause c)))))LAXIS";
}

int main(int argc,char** argv) try {
    require(argc==2 || argc==3,"pass lib/ftp.lxs and optionally an already compiled companion");
    std::ifstream input(argv[1],std::ios::binary);
    require(bool(input),"cannot open the unchanged FTP source");
    const auto text=std::string{std::istreambuf_iterator<char>{input},{}};
    const HostLoadSource source{text,"lib/ftp.lxs"};
    const auto no_deps=[](const std::string&) -> HostLoadSource {throw Error("unexpected FTP dependency");};
    const auto image=[&] {
        if (argc==2) return laxis::aot::compile_file("<entry>",source,no_deps);
        std::ifstream saved(argv[2],std::ios::binary);
        require(bool(saved),"cannot open the compiled FTP companion");
        return std::string{std::istreambuf_iterator<char>{saved},{}};
    }();

    const auto txt=[](const std::string& value){return Value(value);};
    const auto ctrl=Value(Symbol{"fixture-control"}), data=Value(Symbol{"fixture-data"});
    const auto i64=[](std::int64_t n){return Value(n);};
    using Events=std::vector<std::string>;
    struct Case {
        Events replies{"220-Multiline","intermediate","220 ready","331 password","230 ok",
                       "200 ascii","229 Entering (|||4242|)","150 data","226 complete","221 bye"};
        std::string username="fixture-user";
        std::string filename="file.txt";
        Events fails;
    };

    const auto run=[&](const Case& test,bool native) {
        std::istringstream in;
        std::ostringstream out;
        Runtime rt(in,out);
        auto& root=NativePairTraceAccess::top_level(rt);
        Events events;
        std::size_t next=0;
        const auto record=[&](const std::string& event) {
            events.push_back(event);
            if (std::find(test.fails.begin(),test.fails.end(),event)!=test.fails.end())
                throw Error(event+" failure");
        };
        const auto bind=[&](const char* name,auto call) {
            rt.bind_host(name,native_pair::CheckedHostPrimitive{name,
                [call](Runtime&,Environment&,const List& values)->Value {return call(values);}});
        };
        bind("tcp-connect",[&](const List& a) {
            require(a==List{txt("fixture.invalid"),i64(21)} ||
                    a==List{txt("fixture.invalid"),i64(4242)},"FTP changed connect arguments");
            const auto open_control=a[1]==i64(21);
            record(open_control?"connect-control":"connect-data");
            return open_control ? ctrl : data;
        });
        bind("tcp-send",[&](const List& a) {
            require(a.size()==2 && a[0]==ctrl,"FTP sent a command on the wrong handle");
            record("send "+*std::get<Text>(a[1].data).storage);
            return Value(true);
        });
        bind("tcp-read-line",[&](const List& a) {
            require(a==List{ctrl},"FTP read a reply on the wrong handle");
            record("read-line");
            return txt(next<test.replies.size()?test.replies[next++]:"");
        });
        bind("tcp-read-all",[&](const List& a) {
            require(a==List{data},"FTP read a payload on the wrong handle");
            record("read-body");
            return txt("fixture payload");
        });
        bind("socket-close",[&](const List& a) {
            require(a==List{ctrl} || a==List{data},"FTP closed an unknown handle");
            record(a[0]==ctrl?"close-control":"close-data");
            return Value(true);
        });
        if (native) {
            (void)laxis::aot::load_file(rt,"<entry>",source,no_deps,image);
            for (const auto* name:{"ftp-reply-more","ftp-reply","ftp-expect","ftp-safe-argument",
                                   "ftp-command","ftp-epsv-port","ftp-login","ftp-transfer","ftp-get-text"}) {
                const auto fn=std::get<std::shared_ptr<Function>>(root.get(name).data);
                require(fn && is_verified_pair_callable(*fn,root),"FTP declaration is not verified native code");
            }
        } else {
            auto reader=Reader(text,source.origin);
            while (const auto form=reader.next()) (void)rt.eval(*form);
        }
        root.define("ftp-fixture-input",Value(List{txt("fixture.invalid"),i64(21),txt(test.username),
                                                 txt("fixture-password"),txt(test.filename)}));
        const auto result=rt.eval(read_one(query));
        return std::pair{result,events};
    };
    const auto both=[&](const Case& c) {
        const auto lhs=run(c,false);
        const auto rhs=run(c,true);
        if (lhs!=rhs) throw Error("FTP differs from reference: "+repr(lhs.first)+" vs "+repr(rhs.first));
        return rhs;
    };
    const Events through_retr{"connect-control","read-line","read-line","read-line",
        "send USER fixture-user\r\n","read-line","send PASS fixture-password\r\n","read-line",
        "send TYPE A\r\n","read-line","send EPSV\r\n","read-line","connect-data",
        "send RETR file.txt\r\n","read-line"};
    auto complete=through_retr;
    complete.insert(complete.end(),{"read-body","close-data","read-line","send QUIT\r\n","read-line","close-control"});
    require(both(Case{})==std::pair{txt("fixture payload"),complete},"FTP changed success ordering");

    auto t=Case{};
    t.replies[7]="550 missing";
    auto failed=through_retr;
    failed.insert(failed.end(),{"close-data","close-control"});
    auto result=both(t);
    require(list(result.first)[1]==txt("FTP server rejected command: 550") && result.second==failed,
            "FTP lost dynamic error or failed to clean up both handles");

    t=Case{};
    t.username="fixture\r\nuser";
    result=both(t);
    require(result.second.empty() && list(result.first)[1]==txt("FTP command contains newline"),
            "FTP attempted a connection before validating input");

    t=Case{};
    t.replies[6]="229 Entering (|||65536|)";
    result=both(t);
    require(std::find(result.second.begin(),result.second.end(),"connect-data")==result.second.end() &&
            result.second.back()=="close-control" && list(result.first)[1]==txt("invalid EPSV port"),
            "FTP accepted an invalid data port or leaked the control handle");

    t=Case{};
    t.replies=Events(256,"intermediate");
    t.replies[0]="220-Multiline";
    result=both(t);
    require(list(result.first)[1]==txt("FTP multiline response limit") &&
            std::count(result.second.begin(),result.second.end(),"read-line")==256 &&
            result.second.back()=="close-control","FTP changed its bounded multiline behavior");

    t=Case{};
    t.fails={"read-body","close-data"};
    result=both(t);
    require(list(result.first)[1]==txt("close-data failure") && result.second.back()=="close-control",
            "FTP changed dual failure precedence or dropped outer cleanup");
    std::cout << "PASS: native FTP reply parsing, input validation, and ordered cleanup with inert transport\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
