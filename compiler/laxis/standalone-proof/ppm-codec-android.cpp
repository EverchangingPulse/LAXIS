#include "graphics.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace lisp;
namespace fs = std::filesystem;
int main(int argc,char** argv) {
    if (argc != 2) return 1;
    const auto root=fs::path(argv[1]);
    const auto file=root/"probe.ppm";
    unsigned checks=0;
    const auto check=[&](bool ok) {
        if (!ok) throw Error("PPM fixture failed at " + std::to_string(checks+1));
        ++checks;
    };
    const auto write=[&](const std::string& bytes) {
        std::ofstream out(file,std::ios::binary);
        if (!out.write(bytes.data(),bytes.size())) throw Error("cannot prepare fixture");
    };
    const auto reject=[&](const std::string& bytes,std::string_view expected) {
        write(bytes);
        try { (void)load_image(file.string()); }
        catch (const Error& e) { check(std::string_view(e.what()).find(expected)!=std::string_view::npos); return; }
        throw Error("unexpected valid PPM");
    };
    const std::string pixels("\0\x0a\xff\x20\x23\x80",6);
    write(" \f# before magic\r\nP6#after magic\n02\v1\r\n255\r\n"+pixels);
    const auto canvas=load_image(file.string());
    check(canvas->width==2 && canvas->height==1);
    check(canvas->pixel(0,0)==0x000aff && canvas->pixel(1,0)==0x202380);
    save_image(*canvas,file.string());
    std::ifstream input(file,std::ios::binary);
    const std::string saved{std::istreambuf_iterator<char>(input),{}};
    check(saved=="P6\n2 1\n255\n"+pixels);
    write(std::string("P6\n1 1\n255 ")+std::string("\x20\x0d\x0a",3));
    check(load_image(file.string())->pixel(0,0)==0x200d0a);
    write(std::string("P6\n1 1\n255\r")+std::string("\x23\x0d\x0a",3));
    check(load_image(file.string())->pixel(0,0)==0x230d0a);
    reject("", "unexpected end of PPM header");
    reject("P3\n2 1\n255\n", "expected binary P6 PPM image");
    reject("P6\n"+std::string(33,'0')+" 1\n255\n", "invalid PPM header");
    reject("P6\n+2 1\n255\n", "invalid PPM number");
    reject("P6\n2147483648 1\n255\n", "invalid PPM number");
    reject("P6\n-2147483648 1\n255\n", "canvas dimensions must be 1..4096");
    reject("P6\n4097 1\n255\n", "canvas dimensions must be 1..4096");
    reject("P6\n1 1\n254\n", "PPM max channel must be 255");
    reject("P6\n1 1\n255", "missing PPM pixel separator");
    reject("P6\n1 1\n255# invalid separator\n", "missing PPM pixel separator");
    reject("P6\n2 1\n255\n"+pixels.substr(0,5), "truncated PPM image");
    try { (void)load_image((root/"unsupported.png").string()); }
    catch (const Error& e) { check(std::string_view(e.what()).find("PNG support not built")!=std::string_view::npos); }
    if (checks!=17) throw Error("missing PPM fixture check");
    std::cout << checks << " PPM codec checks passed\n";
}
