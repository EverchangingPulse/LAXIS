#include "compact_vm_test_access.hpp"
#include "ide_host.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>
using Clock=std::chrono::steady_clock;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    auto source=std::filesystem::path(argv[1]);
    auto root=std::filesystem::temp_directory_path()/("laxis-hotpath-"+std::to_string(Clock::now().time_since_epoch().count()));
    try{
        std::istringstream input;std::ostringstream output;lisp::Runtime runtime(input,output);
        lisp::CompactVmTestAccess::enable(runtime);
        std::ifstream sequence(source/"lib/sequence.lxs"),bytecode(source/"lib/bytecode.lxs");
        if(!sequence||!bytecode)throw lisp::Error("benchmark libraries missing");
        runtime.execute(sequence);runtime.execute(bytecode);
        runtime.eval(lisp::read_one("(def hot-program (bytecode-vm-compile '(true ((x :i64) (y :i64)) :i64 ((argument 0) (push 0) (binary <) (branch ((argument 0) (push 2) (binary +)) ((argument 0) (push 3) (binary *))) (argument 1) (push 0) (binary =) (branch ((push 7)) ((push 100) (argument 1) (binary /))) (binary +)))))"));
        auto form=lisp::read_one("(bytecode-vm-run hot-program '(2 10))");std::vector<double> times;
        for(int repeat=0;repeat<5;repeat++){
            auto start=Clock::now();lisp::Value result;for(int i=0;i<400;i++)result=runtime.eval(form);auto end=Clock::now();
            if(lisp::repr(result)!="16")throw lisp::Error("bytecode benchmark result mismatch");
            times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
        }
        std::sort(times.begin(),times.end());std::cout<<"compact bytecode branches: median "<<std::fixed<<std::setprecision(3)<<times[2]<<" ms for 400 calls\n";
        std::ifstream algorithms(source/"examples/parallel.lisp");
        if(!algorithms)throw lisp::Error("benchmark algorithms missing");
        runtime.execute(algorithms);auto recursive=lisp::read_one("(fib-naive 24)");times.clear();
        for(int repeat=0;repeat<5;repeat++){
            auto start=Clock::now();auto result=runtime.eval(recursive);auto end=Clock::now();
            if(lisp::repr(result)!="46368")throw lisp::Error("interpreter benchmark result mismatch");
            times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
        }
        std::sort(times.begin(),times.end());std::cout<<"interpreter fibonacci n=24: median "<<times[2]<<" ms per call\n";
        std::ifstream programInput(source/"android/app/src/main/assets/studio.lisp");std::string program{std::istreambuf_iterator<char>(programInput),{}};
        if(program.empty())throw lisp::Error("IDE source missing");
        std::vector<double> freshStartup, reopenedStartup;
        for (int sample = 0; sample < 9; ++sample) {
            const auto workspace = root / ("startup-" + std::to_string(sample));
            for (auto* samples : {&freshStartup, &reopenedStartup}) {
                const auto start = Clock::now();
                lisp::IdeHost startupHost(workspace, program);
                auto view = startupHost.dispatch("init", "legacy", "");
                const auto end = Clock::now();
                if (lisp::IdeHost::json(view).find("LAXIS Studio / Workspace") == std::string::npos)
                    throw lisp::Error("IDE startup did not return the workspace view");
                samples->push_back(std::chrono::duration<double, std::milli>(end - start).count());
            }
            std::filesystem::remove_all(workspace);
        }
        auto reportStartup = [](const char* label, std::vector<double>& samples) {
            std::sort(samples.begin(), samples.end());
            std::cout << "Host IDE " << label << " startup: median " << samples[samples.size() / 2]
                      << " ms, maximum " << samples.back() << " ms across " << samples.size() << " launches\n";
        };
        reportStartup("fresh workspace", freshStartup);
        reportStartup("existing workspace", reopenedStartup);
        lisp::IdeHost host(root,program);host.dispatch("init","legacy","");auto layoutPath=root/"ide/layout.lxd";
        std::ifstream layoutInput(layoutPath);std::string layout{std::istreambuf_iterator<char>(layoutInput),{}};
        std::string marker="(tool-launcher (scroll 1";auto pos=layout.find(marker);if(pos==std::string::npos)throw lisp::Error("missing layout section");
        std::string nodes;for(int i=0;i<200;i++)nodes+=" (button -32 \"panel\" \"PERF-"+std::to_string(i)+"#\" \"save\" \"\")";
        layout.insert(pos+marker.size(),nodes);host.dispatch("layout-edit","","");
        times.clear();
        for(int repeat=0;repeat<5;repeat++){
            auto start=Clock::now();auto result=host.dispatch("layout-designer","",layout);auto end=Clock::now();auto json=lisp::IdeHost::json(result);
            if(json.find("layout-designer")==std::string::npos||json.find("PERF-199#")==std::string::npos){std::ifstream diagnostic(root/"ide/.laxis-last-condition.lisp");std::string detail{std::istreambuf_iterator<char>(diagnostic),{}};throw lisp::Error("layout benchmark result mismatch: "+detail+"; view tail: "+json.substr(json.size()>1800?json.size()-1800:0));}
            times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
        }
        std::sort(times.begin(),times.end());std::cout<<"layout designer 200 siblings: median "<<times[2]<<" ms per request\n";
        const std::string editorPath = "src/benchmark-large.lisp";
        std::string editorSource;
        const std::string line = "(+ 1 2) ; editor benchmark fixture\n";
        while (editorSource.size() < 256 * 1024) editorSource += line;
        host.dispatch("new", editorPath, "");
        times.clear();
        for (int sample = 0; sample < 9; ++sample) {
            auto edited = editorSource + "; revision " + std::to_string(sample);
            const auto start = Clock::now();
            auto result = host.dispatch("save", "", edited);
            const auto end = Clock::now();
            if (lisp::IdeHost::json(result).find("Saved " + editorPath) == std::string::npos)
                throw lisp::Error("large editor save did not report success");
            std::ifstream saved(root / editorPath, std::ios::binary);
            std::string contents{std::istreambuf_iterator<char>(saved), {}};
            if (contents != edited) throw lisp::Error("large editor save content mismatch");
            times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
        }
        std::sort(times.begin(), times.end());
        std::cout << "Host IDE 256 KiB editor save: median " << times[times.size() / 2]
                  << " ms, maximum " << times.back() << " ms across " << times.size() << " saves\n";
        std::filesystem::remove_all(root);return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';std::filesystem::remove_all(root);return 1;}
}
