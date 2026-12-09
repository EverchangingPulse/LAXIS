#pragma once

// Offline, bounded spoken-code syntax. This adapter does not recognize speech,
// touch a buffer, evaluate a form, or enable reader extensions.
#include "editor_refactor_syntax.hpp"
#include <algorithm>
#include <array>
#include <optional>
#include <utility>

namespace lisp {
namespace editor_voice_code_detail {

constexpr std::size_t max_input=4096, max_words=512, max_output=8192;

enum class Kind { Word, Atom, Opener, Closer, Prefix, Break, Suffix };
struct Token {
    std::string text;
    Kind kind;
    std::size_t start=0, end=0;
};
using Tokens=std::vector<Token>;

inline char lower(char c){return c>='A'&&c<='Z'?char(c+('a'-'A')):c;}
inline char upper(char c){return c>='a'&&c<='z'?char(c-('a'-'A')):c;}
inline bool digit(char c){return c>='0'&&c<='9';}
inline bool letter(char c){return lower(c)>='a'&&lower(c)<='z';}
inline bool whitespace(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
inline std::string downcase(std::string_view text){
    std::string result(text);std::transform(result.begin(),result.end(),result.begin(),lower);return result;
}
inline bool word(const Token& item,std::string_view key){
    return item.kind==Kind::Word&&item.text.size()==key.size()&&
           std::equal(item.text.begin(),item.text.end(),key.begin(),[](char a,char b){return lower(a)==b;});
}
inline bool opene(char c){return c=='('||c=='[';}
inline bool closee(char c){return c==')'||c==']';}
inline bool prefix(char c){return c=='\''||c=='`'||c==',';}
inline bool surface_delimiter(char c){
    return opene(c)||closee(c)||prefix(c)||c=='"'||c==';'||whitespace(c);
}

inline bool command_at(std::string_view input,std::size_t offset,std::string_view command){
    if(offset+command.size()>input.size()||
       !std::equal(command.begin(),command.end(),input.begin()+offset,
                   [](char a,char b){return a==lower(b);}))return false;
    return offset+command.size()==input.size()||surface_delimiter(input[offset+command.size()]);
}

inline Tokens tokenize(std::string_view input){
    if(input.empty()||input.size()>max_input||!unicode::valid(input))
        throw Error("Dictation needs a nonempty UTF-8 transcript of at most 4096 bytes");
    for(unsigned char c:input)
        if(c==0x7f||(c<0x20&&!whitespace(static_cast<char>(c))))
            throw Error("Dictation contains an unsupported control character");
    Tokens tokens;
    for(std::size_t i=0;i<input.size();){
        const auto start=i; const auto c=input[i++];
        Kind kind;
        if(c=='\n')kind=Kind::Break;
        else if(whitespace(c))continue;
        else if(opene(c))kind=Kind::Opener;
        else if(closee(c))kind=Kind::Closer;
        else if(c==';')throw Error("Say 'string … end string' to dictate literal punctuation; comments are not inferred");
        else if(prefix(c)){
            kind=Kind::Prefix;
            if(c==','&&i<input.size()&&input[i]=='@')++i;
        }else if(c=='"'){
            kind=Kind::Atom;
            bool terminated=false;
            while(i<input.size()){
                const auto x=input[i++];
                if(x=='\\'&&i<input.size())++i;
                else if(x=='"'){terminated=true;break;}
            }
            if(!terminated)throw Error("An explicitly quoted string is not closed");
        }else{
            kind=Kind::Word;
            while(i<input.size()&&!surface_delimiter(input[i]))++i;
            const auto term=input.substr(start,i-start);
            const auto literal=tokens.size()>=2&&word(tokens[tokens.size()-2],"literal")&&
                               word(tokens.back(),"symbol");
            if(!literal&&downcase(term)=="string"){
                auto body=i;
                while(body<input.size()&&whitespace(input[body]))++body;
                if(command_at(input,body,"literal")){
                    body+=7;while(body<input.size()&&whitespace(input[body]))++body;
                }
                bool found=false;
                for(auto end=body;end<input.size();++end){
                    if(end!=body&&!whitespace(input[end-1]))continue;
                    if(!command_at(input,end,"end")||end+3>=input.size()||!whitespace(input[end+3]))continue;
                    auto closing=end+3;
                    while(closing<input.size()&&whitespace(input[closing]))++closing;
                    if(!command_at(input,closing,"string"))continue;
                    auto last=end;
                    while(last>body&&whitespace(input[last-1]))--last;
                    i=closing+6;
                    tokens.push_back({repr(Value(std::string(input.substr(body,last-body)))),Kind::Atom,start,i});
                    found=true;break;
                }
                if(!found)throw Error("Finish the literal string with 'end string'");
                if(tokens.size()>max_words)throw Error("Dictation has more than 512 tokens");
                continue;
            }
        }
        if(tokens.size()>=max_words)throw Error("Dictation has more than 512 tokens");
        tokens.push_back({std::string(input.substr(start,i-start)),kind,start,i});
    }
    return tokens;
}

inline bool phrase(const Tokens& tokens,std::size_t at,std::initializer_list<std::string_view> pattern){
    for(auto part:pattern){
        if(at>=tokens.size()||!word(tokens[at++],part))return false;
    }
    return true;
}

inline std::string spelling(std::string_view text){
    // Use the canonical Reader symbol form, not a quoted Lisp value or a
    // literal disguised as a name. The Reader is never given a dispatcher.
    if(text.empty()||text.size()>128||text.find_first_of(" \t\r\n")!=std::string_view::npos||
       text=="."||text.front()==':')
        throw Error("Dictation names must be single Lisp symbols");
    const auto parsed=read_one(std::string(text));
    const auto* id=std::get_if<Symbol>(&parsed.data);
    if(!id||id->lexical_context||id->name()!=text)
        throw Error("Dictation names must be Lisp symbols, not numbers or literals");
    return id->name();
}

inline std::pair<std::string,std::size_t> cased_name(const Tokens& tokens,std::size_t start,std::string_view style){
    std::string result; std::size_t count=0;
    for(auto i=start;i<tokens.size();++i){
        if(phrase(tokens,i,{"end","name"})){
            if(count==0)throw Error("A cased name needs at least one word");
            return {spelling(result),i+2};
        }
        const auto& item=tokens[i];
        if(item.kind!=Kind::Word||item.text.empty()||
           (count==0&&!letter(item.text.front()))||
           !std::all_of(item.text.begin(),item.text.end(),[](char c){return letter(c)||digit(c);}))
            throw Error("Use ASCII letters and digits in a cased name; say 'end name' to finish it");
        auto text=downcase(item.text);
        if(style=="pascal"||(style=="camel"&&count))text[0]=upper(text[0]);
        if(count&&style=="snake")result+='_';
        if(count&&style=="kebab")result+='-';
        result+=text;
        if(result.size()>128)throw Error("A dictated name is too long");
        ++count;
    }
    throw Error("Finish the cased name with 'end name'");
}

inline int small_number(std::string_view name){
    constexpr std::array names{"zero","one","two","three","four","five","six","seven","eight","nine",
        "ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen","seventeen","eighteen","nineteen"};
    const auto found=std::find(names.begin(),names.end(),name);
    return found==names.end()?-1:int(found-names.begin());
}

inline int tens_number(std::string_view name){
    constexpr std::array names{"twenty","thirty","forty","fifty","sixty","seventy","eighty","ninety"};
    const auto found=std::find(names.begin(),names.end(),name);
    return found==names.end()?-1:20+10*int(found-names.begin());
}

inline bool at_word(const Tokens& tokens,std::size_t n,std::string_view target){
    return n<tokens.size()&&word(tokens[n],target);
}

inline std::pair<int,std::size_t> under_hundred(const Tokens& tokens,std::size_t start){
    if(start>=tokens.size()||tokens[start].kind!=Kind::Word)return {-1,start};
    const auto text=downcase(tokens[start].text);
    const auto dash=text.find('-');
    if(dash!=std::string::npos){
        const auto left=tens_number(std::string_view(text).substr(0,dash));
        const auto right=small_number(std::string_view(text).substr(dash+1));
        if(left>=20&&right>0&&right<=9)return {left+right,start+1};
        return {-1,start};
    }
    if(const auto ones=small_number(text);ones>=0)return {ones,start+1};
    if(const auto tens=tens_number(text);tens>=20){
        if(start+1<tokens.size()&&tokens[start+1].kind==Kind::Word){
            const auto one=small_number(downcase(tokens[start+1].text));
            if(one>0&&one<=9)return {tens+one,start+2};
        }
        return {tens,start+1};
    }
    return {-1,start};
}

inline bool decimal_digits(std::string_view text){
    if(text.empty()||!digit(text.front())||!digit(text.back()))return false;
    bool seen=false;
    for(char c:text){
        if(c=='.'&&!seen)seen=true;
        else if(!digit(c))return false;
    }
    return true;
}

inline std::pair<std::string,std::size_t> number(const Tokens& tokens,std::size_t at){
    std::string result;
    if(at_word(tokens,at,"negative")||at_word(tokens,at,"minus")){
        result="-";++at;
    }
    if(at>=tokens.size()||tokens[at].kind!=Kind::Word)
        throw Error("Say a number after 'number'");
    const auto& exact=tokens[at].text;
    if(decimal_digits(exact)){
        result+=exact;++at;
    }else if(result.empty()&&exact.starts_with('-')&&decimal_digits(std::string_view(exact).substr(1))){
        result=exact;++at;
    }else{
        auto [initial,after]=under_hundred(tokens,at);
        if(initial<0)throw Error("Say a decimal number, or spell an English number from zero to 999");
        at=after;
        if(initial>=1&&initial<=9&&at_word(tokens,at,"hundred")){
            ++at;initial*=100;
            const auto and_part=at_word(tokens,at,"and");
            const auto [remainder,end]=under_hundred(tokens,at+(and_part?1:0));
            if(remainder>0){initial+=remainder;at=end;}
        }
        result+=std::to_string(initial);
    }
    if(at_word(tokens,at,"point")){
        if(result.find('.')!=std::string::npos)throw Error("A dictated number has two decimal points");
        result+='.';++at;
        const auto start=result.size();
        while(at<tokens.size()&&tokens[at].kind==Kind::Word){
            const auto& item=tokens[at].text;
            const auto one=small_number(downcase(item));
            if(one>=0&&one<=9)result+=char('0'+one);
            else if(!item.empty()&&std::all_of(item.begin(),item.end(),digit))result+=item;
            else break;
            ++at;
        }
        if(result.size()==start)throw Error("Say one or more digits after 'point'");
    }
    if(at<tokens.size()&&tokens[at].kind==Kind::Word){
        const auto next=downcase(tokens[at].text);
        if(next=="hundred"||next=="thousand"||next=="million"||next=="billion"||next=="trillion")
            throw Error("Say decimal digits for numbers above 999");
        if(under_hundred(tokens,at).first>=0)
            throw Error("Separate dictated numbers by saying 'number' again");
    }
    if(result.size()>128)throw Error("A dictated number is too long");
    return {result,at};
}

inline Tokens normalize(const Tokens& raw){
    struct Command {
        std::string_view spoken[5];
        std::size_t count;
        std::string_view output;
        Kind kind;
    };
    static constexpr Command commands[]{
        {{"open","square","bracket"},3,"[",Kind::Opener},{{"close","square","bracket"},3,"]",Kind::Closer},
        {{"left","square","bracket"},3,"[",Kind::Opener},{{"right","square","bracket"},3,"]",Kind::Closer},
        {{"open","parenthesis"},2,"(",Kind::Opener},{{"close","parenthesis"},2,")",Kind::Closer},
        {{"open","parentheses"},2,"(",Kind::Opener},{{"close","parentheses"},2,")",Kind::Closer},
        {{"left","parenthesis"},2,"(",Kind::Opener},{{"right","parenthesis"},2,")",Kind::Closer},
        {{"open","paren"},2,"(",Kind::Opener},{{"close","paren"},2,")",Kind::Closer},
        {{"open","bracket"},2,"[",Kind::Opener},{{"close","bracket"},2,"]",Kind::Closer},
        {{"left","bracket"},2,"[",Kind::Opener},{{"right","bracket"},2,"]",Kind::Closer},
        {{"quasi","quote"},2,"`",Kind::Prefix},{{"back","tick"},2,"`",Kind::Prefix},
        {{"unquote","splicing"},2,",@",Kind::Prefix},{{"unquote"},1,",",Kind::Prefix},
        {{"single","quote"},2,"'",Kind::Prefix},
        {{"question","mark"},2,"?",Kind::Suffix},{{"exclamation","mark"},2,"!",Kind::Suffix},
        {{"new","line"},2,"\n",Kind::Break},{{"blank","line"},2,"\n\n",Kind::Break},
        {{"divided","by"},2,"/",Kind::Atom},{{"divide","sign"},2,"/",Kind::Atom},
        {{"greater","than"},2,">",Kind::Atom},{{"less","than"},2,"<",Kind::Atom},
        {{"equals","sign"},2,"=",Kind::Atom},{{"equal","sign"},2,"=",Kind::Atom},
        {{"plus"},1,"+",Kind::Atom},{{"minus"},1,"-",Kind::Atom},{{"times"},1,"*",Kind::Atom},
        {{"percent","sign"},2,"%",Kind::Atom},{{"slash"},1,"/",Kind::Atom},
        {{"underscore"},1,"_",Kind::Atom},{{"dot"},1,".",Kind::Atom},
    };
    Tokens tokens;
    for(std::size_t i=0;i<raw.size();){
        const auto& item=raw[i];
        if(phrase(raw,i,{"literal","symbol"})){
            if(i+2>=raw.size()||raw[i+2].kind!=Kind::Word)
                throw Error("Say one symbol after 'literal symbol'");
            tokens.push_back({spelling(raw[i+2].text),Kind::Atom});i+=3;continue;
        }
        if(i+1<raw.size()&&word(raw[i+1],"case")&&
           (word(item,"camel")||word(item,"pascal")||word(item,"snake")||word(item,"kebab"))){
            auto [name,next]=cased_name(raw,i+2,downcase(item.text));
            tokens.push_back({std::move(name),Kind::Atom});i=next;continue;
        }
        if(word(item,"number")){
            auto [digits,next]=number(raw,i+1);
            tokens.push_back({std::move(digits),Kind::Atom});i=next;continue;
        }
        bool replaced=false;
        for(const auto& command:commands){
            if(i+command.count>raw.size())continue;
            bool matched=true;
            for(std::size_t j=0;j<command.count;++j)
                if(!word(raw[i+j],command.spoken[j])){matched=false;break;}
            if(matched){
                tokens.push_back({std::string(command.output),command.kind});
                i+=command.count;replaced=true;break;
            }
        }
        if(!replaced){tokens.push_back(item);++i;}
    }
    return tokens;
}

inline Tokens part(const Tokens& tokens,std::size_t first,std::size_t last){
    return Tokens(tokens.begin()+first,tokens.begin()+last);
}

inline bool matches(char open,char close){return open=='('?close==')':close==']';}

inline std::string code_tokens(const Tokens& tokens){
    std::string out;
    std::vector<char> stack;
    Kind previous=Kind::Break;
    std::string_view previous_atom;
    for(const auto& item:tokens){
        if(item.kind==Kind::Break){
            if(!out.empty())out+=item.text;
            previous=Kind::Break;continue;
        }
        if(item.kind==Kind::Closer){
            if(stack.empty()||!matches(stack.back(),item.text.front()))
                throw Error("Dictated parentheses or square brackets do not match");
            stack.pop_back();
        }
        if(item.kind==Kind::Suffix){
            if(previous!=Kind::Word&&previous!=Kind::Atom)
                throw Error("A dictated suffix requires a symbol immediately before it");
            (void)spelling(previous_atom);
            out+=item.text;
        }else{
            if(previous==Kind::Break)out.append(stack.size()*2,' ');
            else if(previous!=Kind::Opener&&previous!=Kind::Prefix&&item.kind!=Kind::Closer)out+=' ';
            out+=item.text;
        }
        if(item.kind==Kind::Opener){
            if(stack.size()>=64)throw Error("Dictation nesting exceeds 64 levels");
            stack.push_back(item.text.front());
        }
        if(out.size()>max_output)throw Error("Dictated source exceeds 8192 bytes");
        previous=item.kind;
        if(item.kind==Kind::Word||item.kind==Kind::Atom)previous_atom=item.text;
    }
    if(!stack.empty())throw Error("Close each dictated parenthesis or square bracket");
    while(!out.empty()&&whitespace(out.back()))out.pop_back();
    if(out.empty())throw Error("The transcript did not contain code");
    return out;
}

inline void check_forms(const std::string& code,bool one){
    const EditorRefactorSyntax parsed(code);
    const auto& forms=parsed.forms();
    if(forms.empty()||(one&&forms.size()!=1))
        throw Error("Dictate one complete form or say 'new line' between top-level forms");
    for(std::size_t i=1;i<forms.size();++i){
        const auto first=parsed.span(forms[i-1]).end, last=parsed.span(forms[i]).begin;
        if(code.find('\n',first)>=last)
            throw Error("Dictate one complete form or say 'new line' between top-level forms");
    }
}

inline std::size_t form_end(const Tokens& tokens,std::size_t start){
    auto at=start;
    while(at<tokens.size()&&tokens[at].kind==Kind::Prefix)++at;
    if(at>=tokens.size()||tokens[at].kind==Kind::Break)
        throw Error("Finish the dictated quotation with a form");
    if(tokens[at].kind==Kind::Opener){
        std::vector<char> stack;
        for(;at<tokens.size();++at){
            const auto& item=tokens[at];
            if(item.kind==Kind::Opener)stack.push_back(item.text.front());
            else if(item.kind==Kind::Closer){
                if(stack.empty()||!matches(stack.back(),item.text.front()))
                    throw Error("Dictated parentheses or square brackets do not match");
                stack.pop_back();
                if(stack.empty())return at+1;
            }
        }
        throw Error("Close each dictated parenthesis or square bracket");
    }
    iet");
    while(!out.empty()&&whitespace(out.back()))out.pop_back();
    if(out.empty())throw Error("The transcript did not contain code");
    return out;
}

inline void check_forms(const std::string& code,bool one){
    const EditorRefactorSyntax parsed(code);
    const auto& forms=parsed.forms();
    if(forms.empty()||(one&&forms.size()!=1))
        throw Error("Dictate one complete form or say 'new line' between top-level forms");
    for(std::size_t i=1;i<forms.size();++i){
        const auto first=parsed.span(forms[i-1]).end, last=parsed.span(forms[i]).begin;
        if(code.find('\n',first)>=last)
            throw Error("Dictate one complete form or say 'new line' between top-level forms");
    }
}

inline std::size_t form_end(const Tokens& tokens,std::size_t start){
    auto at=start;
    while(at<tokens.size()&&tokens[at].kind==Kind::Prefix)++at;
    if(at>=tokens.size()||tokens[at].kind==Kind::Break)
        throw Error("Finish the dictated quotation with a form");
    if(tokens[at].kind==Kind::Opener){
        std::vector<char> stack;
        for(;at<tokens.size();++at){
            const auto& item=tokens[at];
            if(item.kind==Kind::Opener)stack.push_back(item.text.front());
            else if(item.kind==Kind::Closer){
                if(stack.empty()||!matches(stack.back(),item.text.front()))
                    throw Error("Dictated parentheses or square brackets do not match");
                stack.pop_back();
                if(stack.empty())return at+1;
            }
        }
        throw Error("Close each dictated parenthesis or square bracket");
    }
    if(tokens[at].kind==Kind::Closer||tokens[at].kind==Kind::Suffix)
        throw Error("Dictated closing delimiter or suffix has no matching form");
    ++at;
    if(at<tokens.size()&&tokens[at].kind==Kind::Suffix)++at;
    return at;
}

} // namespace editor_voice_code_detail

// Facts contain already checked single top-level Reader forms. The optional
// keyword is derived only from a deliberately unescaped bare word, so the
// template policy cannot reinterpret names, strings or nested syntax.
inline List editor_voice_code_input(std::string_view transcript){
    using namespace editor_voice_code_detail;
    const auto tokens=normalize(tokenize(transcript));
    List result;
    for(std::size_t i=0;i<tokens.size();){
        const auto& first=tokens[i];
        if(first.kind==Kind::Break){
            result.emplace_back(List{Symbol{"line"},first.text,std::string{},false,false});
            ++i;continue;
        }
        const auto end=form_end(tokens,i);
        auto code=code_tokens(part(tokens,i,end));
        const auto parsed=read_one(code);
        const auto* id=std::get_if<Symbol>(&parsed.data);
        const auto symbol=id&&!id->lexical_context&&id->name()==code&&code.size()<=128&&
            code!="."&&code.front()!=':';
        const auto keyword=end==i+1&&first.kind==Kind::Word?downcase(first.text):std::string{};
        const auto parameter=symbol&&code.front()!='&';
        result.emplace_back(List{Symbol{"code"},std::move(code),keyword,bool(symbol),bool(parameter)});
        i=end;
    }
    return result;
}

inline std::string editor_voice_code_result(const Value& result_value){
    using namespace editor_voice_code_detail;
    const auto result=list(result_value);
    if(result.size()!=2||!std::holds_alternative<Symbol>(result[0].data)||
       !std::holds_alternative<Text>(result[1].data))
        throw Error("The LAXIS dictation planner returned an invalid result");
    const auto& text=*std::get<Text>(result[1].data).storage;
    if(symbol(result[0])=="error")throw Error(text);
    if(symbol(result[0])!="ok")throw Error("The LAXIS dictation planner returned an unknown result");
    if(text.size()>max_output)throw Error("Dictated source exceeds 8192 bytes");
    check_forms(text,false);
    return text;
}

} // namespace lisp
