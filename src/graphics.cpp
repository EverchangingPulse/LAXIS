#include "graphics.hpp"
#ifdef LAXIS_COMPILED_MOBILE_WINDOW
#include "mobile_window.hpp"
#endif
#include "native-pair-bindings.hpp"
#include "native-pair-trace.hpp"
#include <algorithm>
#include <cmath>
#ifdef LAXIS_COMPILED_PPM
#include <fstream>
#endif
#include <limits>

namespace lisp {
#ifdef LAXIS_COMPILED_MOBILE_WINDOW
extern "C" int64_t laxis_reader_mobile_is_open(int64_t);
extern "C" int64_t laxis_reader_mobile_hit_rectangle(int64_t,int64_t,int64_t,int64_t,int64_t,int64_t);
extern "C" int64_t laxis_reader_mobile_touch_needs_hit(int64_t,int64_t);
extern "C" int64_t laxis_reader_mobile_touch_mode(int64_t,int64_t,int64_t);
extern "C" int64_t laxis_reader_mobile_event_mode(int64_t,int64_t,int64_t);
extern "C" int64_t laxis_reader_mobile_drop_event(int64_t);
extern "C" int64_t laxis_reader_mobile_key_mode(int64_t,int64_t,int64_t);
namespace { thread_local std::weak_ptr<MobileWindow> android_window; }

std::shared_ptr<MobileWindow> mobile_window() {
    auto window=android_window.lock();
    return window && laxis_reader_mobile_is_open(window->closed()) ? window : nullptr;
}
WindowPtr make_window(const std::string&,const CanvasPtr& canvas) {
    if (auto old=mobile_window()) old->close();
    auto window=std::make_shared<MobileWindow>(canvas);
    android_window=window;
    return window;
}
void MobileWindow::require_open() const {
    if (!laxis_reader_mobile_is_open(closed_)) throw Error("window closed");
}
void MobileWindow::render() { require_open(); }
const Button* MobileWindow::hit(int x,int y) const {
    for (auto it=buttons_.rbegin();it!=buttons_.rend();++it)
        if (laxis_reader_mobile_hit_rectangle(x,y,it->x,it->y,it->width,it->height)) return &*it;
    return nullptr;
}
void MobileWindow::button(Button b) {
    require_open();
    auto it=std::find_if(buttons_.begin(),buttons_.end(),[&](const Button& item){return item.id==b.id;});
    if (it==buttons_.end()) buttons_.push_back(std::move(b));
    else *it=std::move(b);
}
Value MobileWindow::event(bool wait) {
    switch (laxis_reader_mobile_event_mode(closed_,events_.size(),wait)) {
        case 0: return List{Symbol{"close"}};
        case 1: { auto value=std::move(events_.front()); events_.pop_front(); return value; }
        case 2: return Unit{};
        default: throw Error("mobile window-wait would block; use window-poll in a touch handler");
    }
}
Value MobileWindow::size() {
    require_open(); return List{std::int64_t(canvas_->width),std::int64_t(canvas_->height)};
}
void MobileWindow::close() { closed_=true; events_.clear(); pressed_.reset(); }
void MobileWindow::key(bool pressed,const std::string& value) {
    const auto mode=laxis_reader_mobile_key_mode(closed_,value.size(),pressed);
    if (mode==-2) throw Error("window closed");
    if (mode==-1) throw Error("invalid preview key");
    if (laxis_reader_mobile_drop_event(events_.size())) events_.pop_front();
    events_.push_back(List{Symbol{mode?"key-down":"key-up"},Value(value)});
}
void MobileWindow::touch(int action,int x,int y) {
    const auto* button=laxis_reader_mobile_touch_needs_hit(closed_,action)?hit(x,y):nullptr;
    const auto mode=laxis_reader_mobile_touch_mode(closed_,action,button && pressed_ && button->id==*pressed_);
    switch (mode) {
        case 0: return;
        case 1: pressed_=button?std::optional(button->id):std::nullopt; return;
        case 2: pressed_.reset(); return;
        default: break;
    }
    if (laxis_reader_mobile_drop_event(events_.size())) events_.pop_front();
    if (mode==4) events_.push_back(List{Symbol{"click"},Value(button->id),std::int64_t(x),std::int64_t(y)});
    else events_.push_back(List{Symbol{mode==3?"pointer-move":"pointer-up"},std::int64_t(x),std::int64_t(y)});
    if (mode!=3) pressed_.reset();
}
#endif
#ifdef LAXIS_COMPILED_PPM
extern "C" int64_t laxis_reader_ppm_header_size(std::istream*);
extern "C" int64_t laxis_reader_ppm_write_header(std::ostream*,int64_t,int64_t);
extern "C" int64_t laxis_reader_ppm_decode_rgb(const unsigned char*,Color*,int64_t,int64_t);
extern "C" int64_t laxis_reader_ppm_encode_rgb(const Color*,unsigned char*,int64_t,int64_t);
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_ppm_peek(std::istream* in) {
    return in->peek();
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_ppm_get(std::istream* in) {
    return in->get();
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_ppm_put(std::ostream* out,int64_t byte) {
    return out->put(static_cast<char>(byte))?0:-1;
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_ppm_store_color(Color* out,int64_t i,int64_t color) {
    out[i]=static_cast<Color>(color); return 0;
}
extern "C" __attribute__((visibility("hidden"))) int64_t laxis_ppm_store_byte(unsigned char* out,int64_t i,int64_t byte) {
    out[i]=static_cast<unsigned char>(byte); return 0;
}
CanvasPtr load_image(const std::string& path) {
    if (path.ends_with(".png")) throw Error("PNG support not built; use PPM");
    std::ifstream in(path,std::ios::binary);
    if (!in) throw Error("expected binary P6 PPM image");
    const auto dimensions=laxis_reader_ppm_header_size(&in);
    switch (dimensions) {
        case -1: throw Error("unexpected end of PPM header");
        case -2: throw Error("invalid PPM header");
        case -3: throw Error("expected binary P6 PPM image");
        case -4: throw Error("invalid PPM number");
        case -5: throw Error("PPM max channel must be 255");
        case -6: throw Error("missing PPM pixel separator");
        case -7: throw Error("canvas dimensions must be 1..4096");
        default: break;
    }
    auto canvas=std::make_shared<Canvas>(dimensions/8192,dimensions%8192,0);
    std::vector<unsigned char> data(canvas->pixels.size()*3);
    if (!in.read(reinterpret_cast<char*>(data.data()),data.size())) throw Error("truncated PPM image");
    if (laxis_reader_ppm_decode_rgb(data.data(),canvas->pixels.data(),0,canvas->pixels.size()))
        throw Error("PPM decoding failed");
    return canvas;
}
void save_image(const Canvas& canvas,const std::string& path) {
    if (path.ends_with(".png")) throw Error("PNG support not built; use PPM");
    std::vector<unsigned char> data(canvas.pixels.size()*3);
    if (laxis_reader_ppm_encode_rgb(canvas.pixels.data(),data.data(),0,canvas.pixels.size()))
        throw Error("PPM encoding failed");
    std::ofstream out(path,std::ios::binary);
    if (laxis_reader_ppm_write_header(&out,canvas.width,canvas.height) ||
        !out.write(reinterpret_cast<const char*>(data.data()),data.size()))
        throw Error("PPM write failed");
}
#endif
Canvas::Canvas(int w, int h, Color background) : width(w), height(h) {
    if (w < 1 || h < 1 || w > 4096 || h > 4096) throw Error("canvas dimensions must be 1..4096");
    pixels.assign(static_cast<std::size_t>(w) * h, background);
}
bool Canvas::inside(int x, int y) const { return x >= 0 && y >= 0 && x < width && y < height; }
void Canvas::pixel(int x, int y, Color color) {
    if (inside(x,y)) pixels[static_cast<std::size_t>(y) * width + x] = color;
}
Color Canvas::pixel(int x, int y) const {
    if (!inside(x,y)) throw Error("pixel outside canvas");
    return pixels[static_cast<std::size_t>(y) * width + x];
}
void Canvas::rectangle(int x, int y, int w, int h, Color color) {
    if (w < 0 || h < 0) throw Error("negative rectangle dimensions");
    auto left = std::clamp(x, 0, width), right = std::clamp(x + w, 0, width);
    for (auto row = std::clamp(y, 0, height); row < std::clamp(y + h, 0, height); ++row) {
        auto base = pixels.begin() + static_cast<std::size_t>(row) * width;
        std::fill(base + left, base + right, color);
    }
}
void Canvas::line(int x, int y, int end_x, int end_y, Color color) {
    auto dx = std::abs(end_x - x), sx = x < end_x ? 1 : -1;
    auto dy = -std::abs(end_y - y), sy = y < end_y ? 1 : -1;
    auto error = dx + dy;
    for (;;) {
        pixel(x,y,color);
        if (x == end_x && y == end_y) return;
        auto e = 2 * error;
        if (e >= dy) { error += dy; x += sx; }
        if (e <= dx) { error += dx; y += sy; }
    }
}
void Canvas::circle(int x, int y, int radius, Color color) {
    if (radius < 0 || radius > 8192) throw Error("circle radius must be 0..8192");
    for (auto row = std::max(0, y - radius); row <= std::min(height - 1, y + radius); ++row) {
        auto dy = row - y;
        auto dx = static_cast<int>(std::sqrt(radius * radius - dy * dy));
        rectangle(x-dx,row,2*dx+1,1,color);
    }
}
void Canvas::blit(const Canvas& source, int x, int y) {
    if (&source == this) { Canvas copy(source); blit(copy, x, y); return; }
    auto left = std::max(0, x), right = std::min(width, x + source.width);
    if (left >= right) return;
    for (auto row = std::max(0, y); row < std::min(height, y + source.height); ++row) {
        auto from = source.pixels.begin() + static_cast<std::size_t>(row-y)*source.width + left-x;
        auto to = pixels.begin() + static_cast<std::size_t>(row)*width + left;
        std::copy_n(from,right-left,to);
    }
}
bool Button::contains(int px, int py) const { return px >= x && py >= y && px < x+width && py < y+height; }
namespace {
void arity(const List& a, std::size_t n) { if (a.size() != n) throw Error("incorrect argument count"); }
int coordinate(const Value& v) {
    auto n = integer(v);
    if (n < -1000000 || n > 1000000) throw Error("coordinate out of range");
    return static_cast<int>(n);
}
Color color(const Value& v) {
    auto n = integer(v);
    if (n < 0 || n > 0xffffff) throw Error("RGB color out of range");
    return static_cast<Color>(n);
}
std::string text(const Value& v) {
    if (auto t = std::get_if<Text>(&v.data)) return *t->storage;
    throw Error("expected string");
}
CanvasPtr canvas(const Value& v) {
    if (auto c = std::get_if<CanvasPtr>(&v.data)) return *c;
    throw Error("expected canvas");
}
WindowPtr window(const Value& v) {
    if (auto w = std::get_if<WindowPtr>(&v.data)) return *w;
    throw Error("expected window");
}
}
std::int64_t native_pair::layout_number(LayoutScalar operation,const List& args) {
    using Op=LayoutScalar;
    switch (operation) {
    case Op::Anchor: {
        arity(args,4);
        const auto extent=coordinate(args[0]), n=coordinate(args[1]), d=coordinate(args[2]), offset=coordinate(args[3]);
        if (extent<0 || d<=0) throw Error("invalid anchor extent or denominator");
        return std::int64_t(extent)*n/d+offset;
    }
    case Op::Center:
        arity(args,2);
        return (std::int64_t(coordinate(args[0]))-coordinate(args[1]))/2;
    case Op::Rgb: {
        arity(args,3);
        std::int64_t result=0;
        for (const auto& channel:args) {
            const auto code=integer(channel);
            if (code<0 || code>255) throw Error("RGB channel out of range");
            result=(result<<8)|code;
        }
        return result;
    }
    default: throw Error("invalid graphics numeric operation");
    }
}
template<native_pair::LayoutScalar Operation>
Value native_pair::LayoutNumberEntry<Operation>::operator()(Runtime& runtime,Environment&,const List& args) const {
    NativePairTraceAccess::require_graphics_context(runtime);
    return layout_number(Operation,args);
}
template<native_pair::HeadlessCanvas Operation>
Value native_pair::HeadlessCanvasEntry<Operation>::operator()(Runtime& rt,Environment&,const List& a) const {
    NativePairTraceAccess::require_main_graphics(rt);
    if constexpr (Operation==HeadlessCanvas::Make) {
        if (a.size() != 2 && a.size() != 3) throw Error("canvas expects width, height, optional color");
        return std::make_shared<Canvas>(coordinate(a[0]), coordinate(a[1]), a.size() == 3 ? color(a[2]) : 0);
    }
    else if constexpr (Operation==HeadlessCanvas::Size) {
        arity(a,1); auto c = canvas(a[0]); return List{std::int64_t(c->width), std::int64_t(c->height)};
    }
    else if constexpr (Operation==HeadlessCanvas::Clear) {
        arity(a,2); auto c=canvas(a[0]); std::fill(c->pixels.begin(),c->pixels.end(),color(a[1])); return c;
    }
    else if constexpr (Operation==HeadlessCanvas::DrawPixel) {
        arity(a,4); auto c=canvas(a[0]); c->pixel(coordinate(a[1]),coordinate(a[2]),color(a[3])); return c;
    }
    else if constexpr (Operation==HeadlessCanvas::Pixel) {
        arity(a,3); return std::int64_t(canvas(a[0])->pixel(coordinate(a[1]),coordinate(a[2])));
    }
    else if constexpr (Operation==HeadlessCanvas::Rectangle) {
        arity(a,6); auto c=canvas(a[0]); c->rectangle(coordinate(a[1]),coordinate(a[2]),coordinate(a[3]),coordinate(a[4]),color(a[5])); return c;
    }
    else if constexpr (Operation==HeadlessCanvas::Line) {
        arity(a,6); auto c=canvas(a[0]); c->line(coordinate(a[1]),coordinate(a[2]),coordinate(a[3]),coordinate(a[4]),color(a[5])); return c;
    }
    else if constexpr (Operation==HeadlessCanvas::Circle) {
        arity(a,5); auto c=canvas(a[0]); c->circle(coordinate(a[1]),coordinate(a[2]),coordinate(a[3]),color(a[4])); return c;
    }
    else if constexpr (Operation==HeadlessCanvas::SaveImage) {
        arity(a,2); save_image(*canvas(a[0]),text(a[1])); return a[1];
    }
    else if constexpr (Operation==HeadlessCanvas::LoadImage) {
        arity(a,1); return load_image(text(a[0]));
    }
    else if constexpr (Operation==HeadlessCanvas::Image) {
        arity(a,4); auto c=canvas(a[0]); c->blit(*canvas(a[1]),coordinate(a[2]),coordinate(a[3])); return c;
    }
}

Value native_pair::call_headless_canvas(Runtime& rt,Environment& env,HeadlessCanvas op,const List& args) {
    switch(op) {
    case HeadlessCanvas::Make: return HeadlessCanvasEntry<HeadlessCanvas::Make>{}(rt,env,args);
    case HeadlessCanvas::Size: return HeadlessCanvasEntry<HeadlessCanvas::Size>{}(rt,env,args);
    case HeadlessCanvas::Clear: return HeadlessCanvasEntry<HeadlessCanvas::Clear>{}(rt,env,args);
    case HeadlessCanvas::DrawPixel: return HeadlessCanvasEntry<HeadlessCanvas::DrawPixel>{}(rt,env,args);
    case HeadlessCanvas::Pixel: return HeadlessCanvasEntry<HeadlessCanvas::Pixel>{}(rt,env,args);
    case HeadlessCanvas::Rectangle: return HeadlessCanvasEntry<HeadlessCanvas::Rectangle>{}(rt,env,args);
    case HeadlessCanvas::Line: return HeadlessCanvasEntry<HeadlessCanvas::Line>{}(rt,env,args);
    case HeadlessCanvas::Circle: return HeadlessCanvasEntry<HeadlessCanvas::Circle>{}(rt,env,args);
    case HeadlessCanvas::Image: return HeadlessCanvasEntry<HeadlessCanvas::Image>{}(rt,env,args);
    case HeadlessCanvas::SaveImage: return HeadlessCanvasEntry<HeadlessCanvas::SaveImage>{}(rt,env,args);
    case HeadlessCanvas::LoadImage: return HeadlessCanvasEntry<HeadlessCanvas::LoadImage>{}(rt,env,args);
    case HeadlessCanvas::Predicate: return ResourceTypeEntry<LayoutScalar::CanvasPredicate>{}(rt,env,args);
    default: throw Error("invalid native headless canvas operation");
    }
}
template<> Value native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::GraphicsCapabilities>::operator()(Runtime& rt,Environment&,const List& a) const {
    NativePairTraceAccess::require_graphics_context(rt);
        arity(a,0);
        return List{Symbol{"software"}, Symbol{"ppm"},
#ifdef LISP_PNG
            Symbol{"png"},
#endif
#ifdef LISP_MOBILE_WINDOW
            Symbol{"mobile"},
#endif
#ifdef LISP_X11
            Symbol{"x11"},
#endif
        };
}
void Runtime::install_graphics(const std::function<std::shared_ptr<Function>(const std::string&, Function::Native)>& bind) {
    auto graphics = [&bind](const char* name, Function::Native native) {
        bind(name,native_pair::CheckedHostPrimitive{name,[native=std::move(native)]
            (Runtime& rt,Environment& env,const List& a)->Value {
                NativePairTraceAccess::require_graphics_context(rt);
                return native(rt,env,a);
            }});
    };
    using native_pair::LayoutScalar;
    using native_pair::LayoutNumberEntry;
    bind("rgb",LayoutNumberEntry<LayoutScalar::Rgb>{});
    bind("canvas",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Make>{});
    bind("canvas-size",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Size>{});
    bind("clear",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Clear>{});
    bind("draw-pixel",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::DrawPixel>{});
    bind("pixel",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Pixel>{});
    bind("draw-rect",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Rectangle>{});
    bind("draw-line",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Line>{});
    bind("draw-circle",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Circle>{});
    bind("draw-image",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::Image>{});
    bind("load-image",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::LoadImage>{});
    bind("save-image",native_pair::HeadlessCanvasEntry<native_pair::HeadlessCanvas::SaveImage>{});
    bind("anchor",LayoutNumberEntry<LayoutScalar::Anchor>{});
    bind("center",LayoutNumberEntry<LayoutScalar::Center>{});
    graphics("window", [](Runtime&, Environment&, const List& a) -> Value { arity(a,2); return make_window(text(a[0]),canvas(a[1])); });
    graphics("window-render", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); window(a[0])->render(); return a[0]; });
    graphics("window-button", [](Runtime&, Environment&, const List& a) -> Value {
        arity(a,7);
        Button b{text(a[1]),text(a[2]),coordinate(a[3]),coordinate(a[4]),coordinate(a[5]),coordinate(a[6])};
        if (b.id.empty() || b.width < 1 || b.height < 1 || b.width > 4096 || b.height > 4096 || b.label.size() > 256 || std::abs(b.x) > 32767 || std::abs(b.y) > 32767) throw Error("invalid button");
        window(a[0])->button(std::move(b)); return a[1];
    });
    graphics("window-poll", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); return window(a[0])->event(false); });
    graphics("window-wait", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); return window(a[0])->event(true); });
    graphics("window-size", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); return window(a[0])->size(); });
    graphics("window-close", [](Runtime&, Environment&, const List& a) -> Value { arity(a,1); window(a[0])->close(); return true; });
    bind("graphics-capabilities",native_pair::RuntimeObservationEntry<native_pair::RuntimeObservation::GraphicsCapabilities>{});
}
}
