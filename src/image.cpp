#include "graphics.hpp"
#include <fstream>
#include <cctype>
#include <charconv>
#ifdef LISP_PNG
#include <png.h>
#endif

namespace lisp {
namespace {
std::string token(std::istream& in) {
    while (true) {
        auto ch = in.peek();
        if (ch == EOF) throw Error("unexpected end of PPM header");
        if (std::isspace(static_cast<unsigned char>(ch))) { in.get(); continue; }
        if (ch == '#') { std::string ignored; std::getline(in,ignored); continue; }
        break;
    }
    std::string text;
    while (in.peek() != EOF && !std::isspace(static_cast<unsigned char>(in.peek())) && in.peek() != '#') {
        if (text.size() >= 32) throw Error("invalid PPM header");
        text += static_cast<char>(in.get());
    }
    return text;
}
int number(const std::string& text) {
    int n = 0;
    auto [end,ec] = std::from_chars(text.data(),text.data()+text.size(),n);
    if (ec != std::errc{} || end != text.data()+text.size()) throw Error("invalid PPM number");
    return n;
}
std::vector<unsigned char> bytes(const Canvas& canvas) {
    std::vector<unsigned char> data;
    data.reserve(canvas.pixels.size()*3);
    for (auto c : canvas.pixels) { data.push_back(c>>16); data.push_back(c>>8); data.push_back(c); }
    return data;
}
void unpack(Canvas& c, const std::vector<unsigned char>& data) {
    for (std::size_t i=0; i<c.pixels.size(); ++i) c.pixels[i] = (Color(data[i*3])<<16) | (Color(data[i*3+1])<<8) | data[i*3+2];
}
#ifdef LISP_PNG
struct PngImage {
    png_image image{};
    PngImage() { image.version=PNG_IMAGE_VERSION; }
    ~PngImage() { png_image_free(&image); }
};
#endif
}
CanvasPtr load_image(const std::string& path) {
    if (path.ends_with(".png")) {
#ifdef LISP_PNG
        PngImage p;
        if (!png_image_begin_read_from_file(&p.image,path.c_str())) throw Error("PNG open failed");
        if (p.image.width > 4096 || p.image.height > 4096) throw Error("PNG too large");
        auto canvas = std::make_shared<Canvas>(p.image.width,p.image.height,0);
        p.image.format=PNG_FORMAT_RGB;
        std::vector<unsigned char> data(PNG_IMAGE_SIZE(p.image));
        png_color black{};
        if (!png_image_finish_read(&p.image,&black,data.data(),0,nullptr)) throw Error("PNG decoding failed");
        unpack(*canvas,data); return canvas;
#else
        throw Error("PNG support not built; use PPM");
#endif
    }
    std::ifstream in(path,std::ios::binary);
    if (!in || token(in)!="P6") throw Error("expected binary P6 PPM image");
    auto w=number(token(in)), h=number(token(in));
    if (number(token(in))!=255) throw Error("PPM max channel must be 255");
    auto sep=in.get();
    if (sep==EOF || !std::isspace(static_cast<unsigned char>(sep))) throw Error("missing PPM pixel separator");
    if (sep=='\r' && in.peek()=='\n') in.get();
    auto c=std::make_shared<Canvas>(w,h,0);
    std::vector<unsigned char> data(c->pixels.size()*3);
    if (!in.read(reinterpret_cast<char*>(data.data()),data.size())) throw Error("truncated PPM image");
    unpack(*c,data); return c;
}
void save_image(const Canvas& canvas, const std::string& path) {
    auto data=bytes(canvas);
    if (path.ends_with(".png")) {
#ifdef LISP_PNG
        PngImage p;
        p.image.width=canvas.width; p.image.height=canvas.height; p.image.format=PNG_FORMAT_RGB;
        if (!png_image_write_to_file(&p.image,path.c_str(),0,data.data(),0,nullptr)) throw Error("PNG write failed");
        return;
#else
        throw Error("PNG support not built; use PPM");
#endif
    }
    std::ofstream out(path,std::ios::binary);
    out<<"P6\n"<<canvas.width<<' '<<canvas.height<<"\n255\n";
    if (!out.write(reinterpret_cast<const char*>(data.data()),data.size())) throw Error("PPM write failed");
}
}
