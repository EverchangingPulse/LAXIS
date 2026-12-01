#include "mobile_window.hpp"
#include <sstream>
#include <iostream>
#include <filesystem>
int main() {
    try {
        std::istringstream input; std::ostringstream output; lisp::Runtime rt(input,output);
        int checks=0;
        auto eval=[&](const std::string& code){return rt.eval(lisp::read_one(code));};
        auto check=[&](const std::string& code,const std::string& expected){ auto actual=lisp::repr(eval(code)); if(actual!=expected) throw lisp::Error(code+": "+actual+" != "+expected); ++checks; };
        check("(def c (canvas 80 60 (rgb 0 0 0)))","<canvas>");
        check("(canvas-size c)","(80 60)");
        eval("(draw-pixel c 1 1 16711680)"); check("(pixel c 1 1)","16711680");
        eval("(draw-rect c -2 -2 5 5 65280)"); check("(pixel c 0 0)","65280");
        eval("(draw-line c 10 10 20 20 255)"); check("(pixel c 20 20)","255");
        eval("(draw-circle c 40 30 5 16777215)"); check("(pixel c 40 30)","16777215");
        eval("(def img (canvas 3 2 123456))");
        auto path=std::filesystem::temp_directory_path()/"native-lisp-mobile-test.ppm";
        eval("(save-image img \""+path.string()+"\")"); eval("(def loaded (load-image \""+path.string()+"\"))"); std::filesystem::remove(path);
        check("(canvas-size loaded)","(3 2)"); eval("(draw-image c loaded 79 59)"); check("(pixel c 79 59)","123456");
        check("(center 80 20)","30"); check("(anchor 80 1 4 3)","23");
        check("(def w (window \"test\" c))","<window>"); check("(window-size w)","(80 60)");
        eval("(window-button w \"go\" \"Go\" 10 10 20 20)"); eval("(def clicks 0)");
        auto w=lisp::mobile_window(); if(!w||w->buttons().size()!=1) throw lisp::Error("missing window/button"); ++checks;
        w->touch(0,15,15);w->touch(1,15,15);check("(def e (window-poll w))","(click \"go\" 15 15)");
        check("(if (= (car e) 'click) (set clicks (+ clicks 1)) clicks)","1");
        w->touch(0,15,15);w->touch(1,50,50);check("(window-poll w)","(pointer-up 50 50)");
        w->touch(0,15,15);w->touch(3,15,15);w->touch(1,15,15);check("(window-poll w)","(pointer-up 15 15)");
        w->touch(2,31,42);check("(window-poll w)","(pointer-move 31 42)");
        w->key(true,"A");check("(window-poll w)","(key-down \"A\")");
        w->key(false,"A");check("(window-poll w)","(key-up \"A\")");
        check("(window-poll w)","unit");check("(window-close w)","true"); if(lisp::mobile_window()) throw lisp::Error("window still visible"); ++checks;
        std::cout<<checks<<" mobile graphics checks passed\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
