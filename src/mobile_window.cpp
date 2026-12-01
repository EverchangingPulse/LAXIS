#include "mobile_window.hpp"
#include <algorithm>
namespace lisp {
namespace { thread_local std::weak_ptr<MobileWindow> current; }
std::shared_ptr<MobileWindow> mobile_window() {
    auto w = current.lock();
    return w && !w->closed() ? w : nullptr;
}
WindowPtr make_window(const std::string&, const CanvasPtr& canvas) {
    if (auto old = mobile_window()) old->close();
    auto w = std::make_shared<MobileWindow>(canvas);
    current = w;
    return w;
}
void MobileWindow::require_open() const { if (closed_) throw Error("window closed"); }
void MobileWindow::render() { require_open(); }
const Button* MobileWindow::hit(int x, int y) const {
    for (auto it = buttons_.rbegin(); it != buttons_.rend(); ++it) if (it->contains(x,y)) return &*it;
    return nullptr;
}
void MobileWindow::button(Button b) {
    require_open();
    auto it = std::find_if(buttons_.begin(), buttons_.end(), [&](const Button& item){ return item.id == b.id; });
    if (it == buttons_.end()) buttons_.push_back(std::move(b)); else *it = std::move(b);
}
Value MobileWindow::event(bool wait) {
    if (closed_) return List{Symbol{"close"}};
    if (events_.empty()) {
        if (wait) throw Error("mobile window-wait would block; use window-poll in a touch handler");
        return Unit{};
    }
    auto v = std::move(events_.front()); events_.pop_front(); return v;
}
Value MobileWindow::size() { require_open(); return List{std::int64_t(canvas_->width),std::int64_t(canvas_->height)}; }
void MobileWindow::close() { closed_ = true; events_.clear(); pressed_.reset(); }
void MobileWindow::key(bool pressed,const std::string& value){
    require_open();if(value.empty()||value.size()>256)throw Error("invalid preview key");
    if(events_.size()>=256)events_.pop_front();
    events_.push_back(List{Symbol{pressed?"key-down":"key-up"},Value(value)});
}
void MobileWindow::touch(int action, int x, int y) {
    if (closed_) return;
    if (action == 0) { auto b=hit(x,y); pressed_=b ? std::optional(b->id) : std::nullopt; return; }
    if (action == 3) { pressed_.reset(); return; }
    if (action != 1 && action != 2) return;
    if (events_.size() >= 256) events_.pop_front();
    if (action == 2) { events_.push_back(List{Symbol{"pointer-move"},std::int64_t(x),std::int64_t(y)}); return; }
    auto b=hit(x,y);
    if (b && pressed_ && b->id == *pressed_) events_.push_back(List{Symbol{"click"},Value(b->id),std::int64_t(x),std::int64_t(y)});
    else events_.push_back(List{Symbol{"pointer-up"},std::int64_t(x),std::int64_t(y)});
    pressed_.reset();
}
}
