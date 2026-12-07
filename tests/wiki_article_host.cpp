#include "ide_host.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <filesystem>

std::string read(const char* path) {
    std::ifstream input(path,std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open source");
    return {std::istreambuf_iterator<char>(input),{}};
}

int main(int argc,char** argv) {
    using lisp::IdeHost;
    namespace fs=std::filesystem;
    if (argc != 4) return 2;
    const auto old=read(argv[1]);
    const auto source=read(argv[2]);
    const fs::path root=argv[3];
    if (old==source) throw std::runtime_error("Old and new sources unexpectedly identical");
    if (std::getenv("LAXIS_TEST_FINGERPRINT")) {
        IdeHost probe(root,old+"\n(defn dispatch (e a b) (host-content-id (list (host-read \"old.lxs\"))))\n");
        std::ofstream(root/"old.lxs",std::ios::binary)<<old;
        std::cout << IdeHost::json(probe.dispatch("hash","","")) << '\n';
        return 0;
    }
    fs::create_directories(root/"ide");
    std::ofstream(root/"ide/studio-active-v239.lxs",std::ios::binary)<<old;
    std::ofstream(root/"ide/studio-live.lxs",std::ios::binary)<<old;
    IdeHost host(root,source);
    host.dispatch("init","","");
    if (read((root/"ide/studio-active-v239.lxs").c_str())!=source)
        throw std::runtime_error("An exact previous bundled active source was not upgraded");
    if (IdeHost::json(host.dispatch("wiki-article-frame","(1000 0 0 300 800 300 200 50 50 150 50 0 50 200 50)",""))!="[1000,0,0]")
        throw std::runtime_error("Gesture ran while wiki was closed");
    auto cons=IdeHost::json(host.dispatch("wiki-search","cons",""));
    if (cons.find("wiki-article")==std::string::npos || cons.find("wiki-link")==std::string::npos)
        throw std::runtime_error("No rich wiki article in the dispatch model");
    if (IdeHost::json(host.dispatch("wiki-article-frame","(1000 0 0 300 800 300 200 50 50 150 50 0 50 200 50)",""))!="[2000,100,50]")
        throw std::runtime_error("Pinch did not return the LAXIS transform");
    auto cdr=IdeHost::json(host.dispatch("wiki-topic","cdr",""));
    if (cdr.find("wiki-search\",\"cdr")==std::string::npos)
        throw std::runtime_error("Related cdr link did not navigate");
    auto back=IdeHost::json(host.dispatch("wiki-back","",""));
    if (back.find("wiki-search\",\"cons")==std::string::npos)
        throw std::runtime_error("Back did not restore cons");
    auto custom=root/"custom";
    fs::create_directories(custom/"ide");
    const auto customSource=old+"\n; User customization must remain intact\n";
    std::ofstream(custom/"ide/studio-active-v239.lxs",std::ios::binary)<<customSource;
    IdeHost customHost(custom,source);
    customHost.dispatch("init","","");
    if(read((custom/"ide/studio-active-v239.lxs").c_str())!=customSource)
        throw std::runtime_error("Existing custom live source was overwritten");
    std::cout<<"PASS: stock live migration, inline navigation, Back, gesture dispatch, and custom source preservation\n";
}
