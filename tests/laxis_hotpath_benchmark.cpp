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
        std::ifstream sequence(source/"lib/sequence.lisp"),bytecode(source/"lib/bytecode.lisp");
        if(!sequence||!bytecode)throw lisp::Error("benchmark libraries missing");
        runtime.execute(sequence);runtime.execute(bytecode);
        runtime.eval(lisp::read_one("(def hot-program (bytecode-compile '(defn branches ((x :i64) (y :i64)) :i64 (+ (if (< x 0) (+ x 2) (* x 3)) (if (= y 0) 7 (/ 100 y))))))"));
        auto form=lisp::read_one("(bytecode-run hot-program '(2 10))");std::vector<double> times;
        for(int repeat=0;repeat<5;repeat++){
            auto start=Clock::now();lisp::Value result;for(int i=0;i<400;i++)result=runtime.eval(form);auto end=Clock::now();
            if(lisp::repr(result)!="16")throw lisp::Error("bytecode benchmark result mismatch");
            times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
        }
        std::sort(times.begin(),times.end());std::cout<<"bytecode branches: median "<<std::fixed<<std::setprecision(3)<<times[2]<<" ms for 400 calls\n";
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
        lisp::IdeHost host(root,program);host.dispatch("init","legacy","");auto layoutPath=root/"ide/layout.lisp";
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
        std::filesystem::remove_all(root);return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';std::filesystem::remove_all(root);return 1;}
}
