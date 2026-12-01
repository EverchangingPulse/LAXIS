#pragma once
#include "graphics.hpp"
#include <deque>
namespace lisp {
class MobileWindow final : public GraphicsWindow {
    CanvasPtr canvas_;
    std::vector<Button> buttons_;
    std::deque<Value> events_;
    std::optional<std::string> pressed_;
    bool closed_ = false;
    const Button* hit(int x, int y) const;
    void require_open() const;
public:
    explicit MobileWindow(CanvasPtr canvas) : canvas_(std::move(canvas)) {}
    void render() override;
    void button(Button button) override;
    Value event(bool wait) override;
    Value size() override;
    void close() override;
    void touch(int action, int x, int y);
    void key(bool pressed, const std::string& value);
    bool closed() const { return closed_; }
    const Canvas& canvas() const { return *canvas_; }
    const std::vector<Button>& buttons() const { return buttons_; }
};
std::shared_ptr<MobileWindow> mobile_window();
}
