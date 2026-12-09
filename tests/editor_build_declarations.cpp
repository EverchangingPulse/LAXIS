#include "editor_build_declarations.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using namespace lisp;

namespace {
int checked=0;
void expect(bool condition) {
    if(!condition)throw std::runtime_error("Build declaration case "+std::to_string(checked+1));
    ++checked;
}
void rejects(std::string_view source,std::string_view path,std::string_view diagnostic) {
    try {
        (void)editor_build_declarations(source,path);
    } catch(const Error& error) {
        expect(std::string_view(error.what()).find(diagnostic)!=std::string_view::npos);
        return;
    }
    expect(false);
}
} // namespace

int main() try {
    constexpr std::string_view path="modules/Greeter/src/display.lxs";
    constexpr std::string_view source=
        "; greeting 🌏\r\n"
        "(defn greet (x) x) (defclass Card () (title))\r\n"
        "(defgeneric draw (card flags))\n"
        "(defmethod draw ((card Card) flags) flags)\n"
        "(defmethod draw ((card OtherCard) flags) flags)\n"
        "(defmethod draw (other (options nil)) options)\n"
        "(defmacro expanding (x) x)\n"
        "'(defn quoted () nil)\n"
        "(do (defn nested () nil))\n"
        "(defmethod draw ((card (invoke arbitrary)) flags) flags)\n"
        "(error \"must not execute\")\n"
        "(defn λé ()\n"
        "  true)\n";
    const auto rows=editor_build_declarations(source,path);
    expect(rows.size()==8);
    expect(rows[0].kind=="function"&&rows[0].name=="greet"&&rows[0].signature.empty());
    expect(rows[0].line==2&&rows[0].column==7&&rows[0].definition_line==2&&rows[0].definition_column==1);
    expect(rows[1].kind=="class"&&rows[1].name=="Card"&&rows[1].line==2&&rows[1].column==30);
    expect(rows[2].kind=="generic"&&rows[2].name=="draw"&&rows[2].line==3);
    expect(rows[3].kind=="method"&&rows[3].name=="draw"&&rows[3].signature=="(Card nil)");
    expect(rows[4].kind=="method"&&rows[4].name=="draw"&&rows[4].signature=="(OtherCard nil)");
    expect(rows[5].signature=="(nil nil)");
    expect(rows[6].kind=="macro"&&rows[6].name=="expanding"&&rows[6].line==7);
    expect(rows[7].name=="λé"&&rows[7].line==12&&rows[7].definition_end_line==13&&rows[7].definition_end_column==8);
    const auto renamed=editor_build_declarations("(defmethod draw ((renamed Card) another) another)",path);
    expect(renamed.size()==1&&rows[3].signature==renamed[0].signature);
    const auto flipped=editor_build_declarations("(defmethod draw (another (renamed Card)) another)",path);
    expect(flipped.size()==1&&flipped[0].signature=="(nil Card)"&&rows[3].signature!=flipped[0].signature);
    const auto shifted=editor_build_declarations("🌿 (defn name () nil)",path);
    expect(shifted.size()==1&&shifted[0].column==12&&shifted[0].definition_column==6);
    expect(editor_build_declarations("(defn missing-body ()) (defn dotted () . 3)",path).empty());
    expect(editor_build_declarations("(defmethod draw ((same Card) same) same)",path).empty());
    expect(editor_build_declarations("; empty\r\n",path).empty());
    rejects("(defn valid () 1) (defn broken (",path,"modules/Greeter/src/display.lxs:1:");
    rejects("(defmacro valid (x) x) #@unsafe 1",path,"reader extension unavailable");
    rejects("(defclass Card () [title))",path,"modules/Greeter/src/display.lxs:1:");
    rejects(std::string("; invalid \xff"),path,"valid UTF-8");
    rejects(std::string("abc\0def",7),path,"valid UTF-8");
    rejects("1","bad\npath","valid logical path");
    rejects(std::string(1024*1024+1,' '),path,"exceeds 1 MiB");
    std::string many;
    for(int count=0;count<4096;++count)many+="nil\n";
    expect(editor_build_declarations(many,path).empty());
    rejects(many+"nil\n",path,"exceeds 4096 forms");
    std::cout<<checked<<" build declaration checks passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<error.what()<<'\n';
    return 1;
}
