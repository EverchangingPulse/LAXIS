#pragma once
#include "lisp.hpp"

namespace lisp {
using Color = std::uint32_t;
struct Canvas {
    int width, height;
    std::vector<Color> pixels;
    Canvas(int w, int h, Color background);
    bool inside(int x, int y) const;
    void pixel(int x, int y, Color color);
    Color pixel(int x, int y) const;
    void rectangle(int x, int y, int w, int h, Color color);
    void line(int x, int y, int end_x, int end_y, Color color);
    void circle(int x, int y, int radius, Color color);
    void blit(const Canvas& source, int x, int y);
};
using CanvasPtr = std::shared_ptr<Canvas>;
struct Button {
    std::string id, label;
    int x, y, width, height;
    bool contains(int px, int py) const;
};
class GraphicsWindow {
public:
    virtual ~GraphicsWindow() = default;
    virtual void render() = 0;
    virtual void button(Button button) = 0;
    virtual Value event(bool wait) = 0;
    virtual Value size() = 0;
    virtual void close() = 0;
};
using WindowPtr = std::shared_ptr<GraphicsWindow>;
WindowPtr make_window(const std::string& title, const CanvasPtr& canvas);
CanvasPtr load_image(const std::string& path);
void save_image(const Canvas& canvas, const std::string& path);
}
