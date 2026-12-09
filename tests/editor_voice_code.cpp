#include "editor_voice_code.hpp"
#include "native-pair-trace.hpp"
#include "port-files.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>

using namespace lisp;
namespace {
int checked=0;
void expect(bool success){
    ++checked;
    if(!success)throw std::runtime_error("Voice-code case "+std::to_string(checked));
}
std::string read(const char* path){
    std::ifstream input(path,std::ios::binary);
    if(!input)throw std::runtime_error("Cannot read dictation compiler input");
    return {std::istreambuf_iterator<char>(input),{}};
}
class Planner {
    std::ostringstream output_;
    std::istringstream input_;
    Runtime runtime_{input_,output_};
    Environment& root_=NativePairTraceAccess::top_level(runtime_);
    Value entry_;
    bool native_;
public:
    Planner(const std::string& source,const std::string& artifact):native_(!artifact.empty()){
        if(native_){
            const auto no_deps=[](const std::string&) -> HostLoadSource {
                throw Error("Unexpected voice planner dependency");
            };
            (void)laxis::aot::load_file(runtime_,"<entry>",{source,"editor-voice-code-native.lxs"},no_deps,artifact);
        }else{
            Reader reader(source,"editor-voice-code-native.lxs");
            while(auto form=reader.next())runtime_.eval(*form);
        }
        entry_=root_.get("rf-native-voice-code");
        const auto fn=std::get<std::shared_ptr<Function>>(entry_.data);
        if(native_&&!is_verified_pair_callable(*fn,root_))
            throw std::runtime_error("Dictation planner is not verified native code");
    }
    std::string preview(std::string_view utterance){
        const Value facts(editor_voice_code_input(utterance));
        const Value quoted(List{Symbol{"quote"},facts});
        const Value call(List{Symbol{"rf-native-voice-code"},quoted});
        if(native_){
            const auto fn=std::get<std::shared_ptr<Function>>(entry_.data);
            return editor_voice_code_result(NativePairTraceAccess::invoke_native_multicall(
                  runtime_,root_,{&call,1},*fn,List{facts}));
        }
        return editor_voice_code_result(runtime_.eval(call));
    }
    bool silent()const{return output_.str().empty();}
};

void rejects(Planner& planner,std::string_view utterance,std::string_view detail={}){
    try{(void)planner.preview(utterance);}
    catch(const std::exception& error){
        if(!detail.empty()&&std::string_view(error.what()).find(detail)==std::string_view::npos)
            throw std::runtime_error("Voice-code case "+std::to_string(checked+1)+": "+error.what());
        expect(true);
        return;
    }
    expect(false);
}

void cases(Planner& planner){
    expect(planner.preview("Open paren plus number twenty one number twenty-one close paren")=="(+ 21 21)");
    expect(planner.preview("open square bracket list number forty two string Héllo,  world! end string close square bracket")==
           "[list 42 \"Héllo,  world!\"]");
    expect(planner.preview("open parenthesis list new line string a; \"quote and 😀 end string new line number two close parenthesis")==
           "(list\n  \"a; \\\"quote and 😀\"\n  2)");
    expect(planner.preview("string end string")=="\"\"");
    expect(planner.preview("string literal Literal? end string")=="\"Literal?\"");
    expect(planner.preview("call print with string literal use end line end string")=="(print \"use end line\")");
    expect(planner.preview("call print with \"end string\"")=="(print \"end string\")");
    expect(planner.preview("call print with string and with from; new line end string")=="(print \"and with from; new line\")");
    expect(planner.preview("call print with string line one\nline two end string")=="(print \"line one\\nline two\")");
    expect(planner.preview("camel case SCOPE Count end name")=="scopeCount");
    expect(planner.preview("snake case scope 2 Count end name")=="scope_2_count");
    expect(planner.preview("kebab case HTTP status code end name")=="http-status-code");
    expect(planner.preview("pascal case HTTP status code end name")=="HttpStatusCode");
    expect(planner.preview("call list question mark with single quote open paren number one close paren")=="(list? '(1))");
    expect(planner.preview("call literal symbol number with number two")=="(number 2)");
    expect(planner.preview("call literal symbol with with number two")=="(with 2)");
    expect(planner.preview("call greet")=="(greet)");
    expect(planner.preview("call show with number one and open paren list number two close paren")==
           "(show 1 (list 2))");
    expect(planner.preview("Define function camel case tally items end name taking x and y returning add x and y")==
           "(defn tallyItems (x y) (+ x y))");
    expect(planner.preview("define function answer taking no arguments returning number forty two")==
           "(defn answer () 42)");
    expect(planner.preview("define count as Number 42")=="(def count 42)");
    expect(planner.preview("set initialCount to number negative one hundred and twenty-three point zero five")==
           "(set initialCount -123.05)");
    expect(planner.preview("subtract number two from number eleven")=="(- 11 2)");
    expect(planner.preview("multiply number three by number six")=="(* 3 6)");
    expect(planner.preview("divide number twenty-four by number two")=="(/ 24 2)");
    expect(planner.preview("add number one hundred and number two")=="(+ 100 2)");
    expect(planner.preview("number two point 12")=="2.12");
    expect(planner.preview("number -12.5")=="-12.5");
    expect(planner.preview("open paren list add plus equal sign close paren")=="(list add + =)");
    expect(planner.preview("open paren eq question mark false true close paren")=="(eq? false true)");
    expect(planner.preview("single quote open paren pair dot number five close paren")=="'(pair . 5)");
    expect(planner.preview("(def α \"🥭\") blank line [list α]")=="(def α \"🥭\")\n\n[list α]");
    expect(planner.preview("(def α \"🥭\")\r\n[list α]")=="(def α \"🥭\")\n[list α]");
    expect(planner.preview("new line (status) new line")=="(status)");
    expect(planner.preview("(error \"must not execute\")")=="(error \"must not execute\")");
    expect(planner.silent());
    rejects(planner,"please put whatever code in my editor","complete form");
    rejects(planner,"call foo bar","plain Lisp symbol");
    rejects(planner,"call name with","missing an expression");
    rejects(planner,"call name with number one and","missing an expression");
    rejects(planner,"define function foo taking x and x returning x","distinct");
    rejects(planner,"define function foo taking &rest returning x","plain Lisp symbol");
    rejects(planner,"define function number seven taking x returning x","plain Lisp symbol");
    rejects(planner,"define function incomplete taking x","returning");
    rejects(planner,"define a as 1 2","complete form");
    rejects(planner,"set a 42","Say 'set NAME to EXPR'");
    rejects(planner,"subtract 2 3","from");
    rejects(planner,"open paren list 9 close bracket","do not match");
    rejects(planner,"open square bracket list 9","Close each");
    rejects(planner,"close paren","no matching");
    rejects(planner,"single quote","Finish");
    rejects(planner,"string unclosed","end string");
    rejects(planner,"camel case no finish","end name");
    rejects(planner,"camel case 🎉 end name","ASCII letters");
    rejects(planner,"snake case end name","at least one");
    rejects(planner,"number thirty four point","digits after");
    rejects(planner,"number negative unknown","decimal number");
    rejects(planner,"open paren list number one thousand close paren","above 999");
    rejects(planner,"open paren list number one two close paren","saying 'number' again");
    rejects(planner,"open paren list 7 question mark close paren","not numbers or literals");
    rejects(planner,"#@do-not-run 42","reader extension unavailable");
    rejects(planner,"#@open-file \"./secrets\"","reader extension unavailable");
    rejects(planner,"open paren list x ; edit close paren","comments are not inferred");
    rejects(planner,std::string("hi\0there",8),"control character");
    rejects(planner,std::string(4097,'a'),"4096");
    rejects(planner," ","did not contain code");
    std::string excessive;
    for(int i=0;i<513;i++)excessive+="x ";
    rejects(planner,excessive,"512 tokens");
    expect(planner.silent());
}
}

int main(int argc,char** argv)try{
    if(argc!=2&&argc!=3)throw std::runtime_error("Pass policy source and optional native artifact");
    Planner planner(read(argv[1]),argc==3?read(argv[2]):std::string{});
    cases(planner);
    std::cout<<checked<<" dictation checks passed ("<<(argc==3?"authenticated native":"portable interpreter")<<")\n";
    return 0;
}catch(const std::exception& error){
    std::cerr<<"After case "<<checked<<": "<<error.what()<<'\n';
    return 1;
}
