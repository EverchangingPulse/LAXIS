#include "ide_host.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs=std::filesystem;
static std::string read(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    if(!in)throw std::runtime_error("missing scope fixture input");
    return {std::istreambuf_iterator<char>{in},{}};
}
static void write(const fs::path& path,std::string_view text) {
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    out.write(text.data(),static_cast<std::streamsize>(text.size()));
    if(!out)throw std::runtime_error("scope fixture write failed");
}
static void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

int main(int argc,char** argv) try {
    using namespace lisp;
    require(argc==4,"pass Studio source, native-startup directory, and disposable workspace");
    const auto source=read(argv[1]);
    const fs::path staged=argv[2], workspace=argv[3];
    require(!fs::exists(workspace),"choose a new disposable workspace path");
    IdeHost::StartupCompanions companions;
    for(const auto& file:fs::directory_iterator(staged/"src/lib"))
        companions.emplace("src/lib/"+file.path().filename().string(),read(file.path()));
    const auto image=read(staged/"studio.lxc");
    IdeHost host(workspace,source,{},{},{},std::string_view(image),companions);
    host.dispatch("init","(360 780 \"Refactor scope check\")","");
    auto project=list(host.dispatch("new-project","RefactorProof","(defn answer (x) (+ x 1))\n"));
    require(project.size()>5,"could not open disposable project");
    const auto active=*std::get<Text>(project[5].data).storage;
    auto lease=list(host.editor_refactor_scope(active));
    require(lease.size()==4&&lease[2]==Value(active),"wrong active file in scope lease");
    const auto manifest=workspace / *std::get<Text>(lease[0].data).storage;
    require(lease[1]==Value(read(manifest)),"wrong manifest bytes in lease");
    require(lease[3]==Value(read(workspace/active)),"wrong persisted source bytes in lease");
    bool rejected=false;
    try{(void)host.editor_refactor_scope("src/unrelated.lxs");}catch(const Error&){rejected=true;}
    require(rejected,"accepted a stale active file");
    auto original=read(manifest);
    require(!original.empty(),"missing manifest");
    write(manifest,original+"\n");
    require(host.editor_refactor_scope(active)!=Value(lease),"manifest edit did not change the lease");
    std::cout<<"PASS: native single-file project proof, manifest snapshot and stale leases\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
