#include "graphics.hpp"
#include <algorithm>
#ifdef LISP_X11
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cstdlib>
#include <bit>
#endif

namespace lisp {
#ifdef LISP_X11
namespace {
unsigned long channel(unsigned value, unsigned long mask) {
    if (!mask) return 0;
    auto shift = std::countr_zero(mask);
    auto max = mask >> shift;
    return ((value * max + 127) / 255 << shift) & mask;
}
unsigned long native_color(Color color, Visual* visual) {
    return channel((color >> 16) & 255, visual->red_mask) |
        channel((color >> 8) & 255, visual->green_mask) |
        channel(color & 255, visual->blue_mask);
}
struct ImageDeleter {
    void operator()(XImage* image) const { if (image) XDestroyImage(image); }
};
class XWindow final : public GraphicsWindow {
    Display* display_ = nullptr;
    ::Window handle_ = 0;
    GC gc_ = nullptr;
    Atom wm_delete_ = 0, wm_protocols_ = 0;
    CanvasPtr canvas_;
    Visual* visual_ = nullptr;
    int depth_ = 0, width_, height_;
    std::vector<Button> buttons_;
    std::optional<std::string> pressed_;
    void require_open() const { if (!handle_) throw Error("window is closed"); }
    void cleanup() {
        if (!display_) return;
        if (handle_) XDestroyWindow(display_,handle_);
        if (gc_) XFreeGC(display_,gc_);
        XCloseDisplay(display_);
        display_=nullptr; handle_=0; gc_=nullptr;
    }
    const Button* hit(int x, int y) const {
        for (auto it=buttons_.rbegin(); it!=buttons_.rend(); ++it) if (it->contains(x,y)) return &*it;
        return nullptr;
    }
    void foreground(Color color) { XSetForeground(display_,gc_,native_color(color,visual_)); }
    void paint_buttons() {
        for (const auto& b : buttons_) {
            foreground(pressed_ && *pressed_==b.id ? 0x254872 : 0x356aa0);
            XFillRectangle(display_,handle_,gc_,b.x,b.y,b.width,b.height);
            foreground(0xffffff);
            XDrawRectangle(display_,handle_,gc_,b.x,b.y,b.width-1,b.height-1);
            XDrawString(display_,handle_,gc_,b.x+8,b.y+std::max(12,b.height/2+4),b.label.c_str(),static_cast<int>(b.label.size()));
        }
    }
    void paint_canvas() {
        auto w=std::min(width_,canvas_->width), h=std::min(height_,canvas_->height);
        foreground(0); XFillRectangle(display_,handle_,gc_,0,0,width_,height_);
        if (w<=0 || h<=0) return;
        std::unique_ptr<XImage,ImageDeleter> image(XCreateImage(display_,visual_,depth_,ZPixmap,0,nullptr,w,h,32,0));
        if (!image) throw Error("cannot create XImage");
        image->data=static_cast<char*>(std::calloc(static_cast<std::size_t>(image->bytes_per_line),h));
        if (!image->data) throw Error("cannot allocate XImage");
        for (int y=0;y<h;++y) for (int x=0;x<w;++x)
            XPutPixel(image.get(),x,y,native_color(canvas_->pixel(x,y),visual_));
        XPutImage(display_,handle_,gc_,image.get(),0,0,0,0,w,h);
    }
public:
    XWindow(const std::string& title, CanvasPtr canvas) : canvas_(std::move(canvas)), width_(canvas_->width), height_(canvas_->height) {
        display_=XOpenDisplay(nullptr);
        if (!display_) throw Error("cannot open X display; start Termux:X11 and set DISPLAY");
        try {
            auto screen=DefaultScreen(display_);
            visual_=DefaultVisual(display_,screen); depth_=DefaultDepth(display_,screen);
            if (visual_->c_class!=TrueColor && visual_->c_class!=DirectColor) throw Error("TrueColor X11 visual required");
            handle_=XCreateSimpleWindow(display_,RootWindow(display_,screen),0,0,width_,height_,0,BlackPixel(display_,screen),BlackPixel(display_,screen));
            if (!handle_) throw Error("window creation failed");
            gc_=XCreateGC(display_,handle_,0,nullptr);
            if (!gc_) throw Error("graphics context creation failed");
            XStoreName(display_,handle_,title.c_str());
            XSelectInput(display_,handle_,ExposureMask|StructureNotifyMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask);
            wm_delete_=XInternAtom(display_,"WM_DELETE_WINDOW",False);
            wm_protocols_=XInternAtom(display_,"WM_PROTOCOLS",False);
            XSetWMProtocols(display_,handle_,&wm_delete_,1);
            XMapWindow(display_,handle_); XSync(display_,False);
        } catch (...) { cleanup(); throw; }
    }
    ~XWindow() override { cleanup(); }
    void render() override { require_open(); paint_canvas(); paint_buttons(); XSync(display_,False); }
    void button(Button button) override {
        require_open();
        auto it=std::find_if(buttons_.begin(),buttons_.end(),[&](const Button& b){return b.id==button.id;});
        if (it==buttons_.end()) buttons_.push_back(std::move(button)); else *it=std::move(button);
    }
    Value event(bool wait) override {
        if (!handle_) return List{Symbol{"close"}};
        for (;;) {
            if (!wait && XPending(display_)==0) return Unit{};
            XEvent e{}; XNextEvent(display_,&e);
            switch (e.type) {
                case Expose: if (e.xexpose.count==0) render(); break;
                case ConfigureNotify: {
                    auto w=e.xconfigure.width,h=e.xconfigure.height;
                    if (w!=width_ || h!=height_) { width_=w;height_=h; render();return List{Symbol{"resize"},std::int64_t(w),std::int64_t(h)}; }
                    break;
                }
                case ButtonPress:
                    if (e.xbutton.button==Button1) { if (auto* b=hit(e.xbutton.x,e.xbutton.y)) pressed_=b->id; else pressed_.reset(); render(); }
                    break;
                case ButtonRelease:
                    if (e.xbutton.button==Button1) {
                        auto previous=std::move(pressed_);pressed_.reset();render();
                        auto* b=hit(e.xbutton.x,e.xbutton.y);
                        if (previous && b && *previous==b->id) return List{Symbol{"click"},Value(b->id),std::int64_t(e.xbutton.x),std::int64_t(e.xbutton.y)};
                        return List{Symbol{"pointer-up"},std::int64_t(e.xbutton.x),std::int64_t(e.xbutton.y)};
                    }
                    break;
                case MotionNotify: return List{Symbol{"pointer-move"},std::int64_t(e.xmotion.x),std::int64_t(e.xmotion.y)};
                case ClientMessage: if (e.xclient.message_type==wm_protocols_ && static_cast<Atom>(e.xclient.data.l[0])==wm_delete_) return List{Symbol{"close"}}; break;
                case DestroyNotify: handle_=0;return List{Symbol{"close"}};
            }
        }
    }
    Value size() override { require_open(); return List{std::int64_t(width_),std::int64_t(height_)}; }
    void close() override { if (handle_) { XDestroyWindow(display_,handle_); handle_=0; XSync(display_,False); } }
};
}
WindowPtr make_window(const std::string& title,const CanvasPtr& canvas) { return std::make_shared<XWindow>(title,canvas); }
#else
WindowPtr make_window(const std::string&,const CanvasPtr&) { throw Error("X11 backend not built; install libx11 and rebuild"); }
#endif
}
