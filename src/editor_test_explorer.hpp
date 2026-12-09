#pragma once

// Android's explorer calls this source/Runtime bridge on its existing worker.
// Discovery uses the stock Reader without dispatch or eval. A run re-discovers
// the id in a fresh checked graph; offsets supplied by the UI are never code.
#include "lisp.hpp"
#include "native-pair-trace.hpp"
#include "native-pair-bindings.hpp"
#include "unicode.hpp"
#include <algorithm>
#include <functional>
#include <map>
#include <limits>
#include <set>
#include <sstream>
#include <streambuf>
#include <string_view>

namespace lisp {
namespace editor_test_detail {

inline constexpr std::size_t source_limit=256*1024, total_limit=2*1024*1024,
    file_limit=32, case_limit=512, form_limit=4096, diagnostics_limit=40000;

inline const std::string& text(const Value& value) {
    const auto* string=std::get_if<Text>(&value.data);
    if(!string)throw Error("Invalid configured test snapshot");
    return *string->storage;
}

inline bool word(const Value& value,std::string_view expected) {
    const auto* identifier=std::get_if<Symbol>(&value.data);
    return identifier&&!identifier->lexical_context&&identifier->name()==expected;
}

inline bool name_ok(std::string_view name) {
    if(name.size()>64||name.empty()||name.front()<'a'||name.front()>'z')return false;
    return std::all_of(name.begin(),name.end(),[](char c) {
        return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-';
    });
}

inline bool file_ok(std::string_view path) {
    if(path.empty()||path.size()>256||!path.ends_with(".lxs")||
       path.front()=='/'||!unicode::valid(path))return false;
    for(char c:path)
        if(c==':'||c=='\\'||static_cast<unsigned char>(c)<32||c==127) return false;
    for(std::size_t begin=0;begin<path.size();) {
        const auto through=path.find('/',begin);
        const auto segment=path.substr(begin,through==std::string_view::npos?
                                            std::string_view::npos:through-begin);
        if(segment.empty()||segment=="."||segment=="..")return false;
        if(through==std::string_view::npos)break;
        begin=through+1;
    }
    return true;
}

struct Source {
    std::string path, bytes;
    std::vector<std::size_t> lines{0};

    Source(std::string path_,std::string bytes_):path(std::move(path_)),bytes(std::move(bytes_)) {
        for(std::size_t i=0;i<bytes.size();++i)
            if(bytes[i]=='\n')lines.push_back(i+1);
    }

    std::size_t position(unsigned line,unsigned column) const {
        if(!line||line>lines.size()||!column)throw Error("Invalid project test origin");
        const auto first=lines[line-1], last=line<lines.size()?lines[line]-1:bytes.size();
        if(column-1>last-first)throw Error("Invalid project test origin column");
        const auto at=first+column-1;
        if(at<bytes.size()&&(static_cast<unsigned char>(bytes[at])&0xc0)==0x80)
            throw Error("Origin is not at a UTF-8 character boundary");
        return at;
    }

    std::pair<std::int64_t,std::int64_t> extent(const Value& value) const {
        const auto& at=value.origin;
        if(!at||at->source!=path||at->previous||at->definition||!at->transformer.empty())
            throw Error("A test location was not from its original file");
        const auto first=position(at->line,at->column), last=position(at->end_line,at->end_column);
        if(first>=last)throw Error("Invalid project test source range");
        return {static_cast<std::int64_t>(first),static_cast<std::int64_t>(last)};
    }

    std::string basename() const {
        const auto slash=path.rfind('/');
        return slash==std::string::npos?path:path.substr(slash+1);
    }
};

inline std::vector<Source> snapshots(const List& files,std::size_t& total,std::set<std::string>& paths) {
    if(files.size()>file_limit)throw Error("Too many configured test files");
    std::vector<Source> result;
    result.reserve(files.size());
    for(const auto& item:files) {
        if(!is_list(item))throw Error("Invalid configured test source");
        const auto row=list(item);
        if(row.size()!=2)throw Error("Invalid configured test source");
        const auto& path=text(row[0]);const auto& bytes=text(row[1]);
        if(!file_ok(path)||!paths.insert(path).second)
            throw Error("Expected distinct configured .lxs files");
        if(bytes.size()>source_limit||bytes.size()>total_limit-total)
            throw Error("The configured test sources exceed the size limit");
        if(!unicode::valid(bytes))throw Error("A configured test source is not valid UTF-8");
        total+=bytes.size();
        result.emplace_back(path,bytes);
    }
    return result;
}

inline bool fixture_value(const Value& value) {
    const auto& data=value.data;
    if(std::holds_alternative<Nil>(data)||std::holds_alternative<Unit>(data)||
       std::holds_alternative<Text>(data)||std::holds_alternative<std::int64_t>(data)||
       std::holds_alternative<bool>(data)||std::holds_alternative<BigInt>(data)||
       std::holds_alternative<double>(data))return true;
    if(!std::holds_alternative<Pair>(data)||!is_list(value))return false;
    const auto fields=list(value);
    return fields.size()==2&&word(fields[0],"quote");
}

struct Fixture {
    std::vector<Value> forms;
    std::map<std::string,std::size_t> named;
    std::vector<std::pair<std::string,std::size_t>> ordered;
    bool single_assertion=false;
    std::string reason;
};

inline Fixture inspect(const Source& source) {
    Fixture result;
    try {
        Reader reader(source.bytes,source.path);
        while(auto value=reader.next()) {
            if(result.forms.size()>=form_limit)throw Error("Test file has too many forms to discover safely");
            result.forms.push_back(std::move(*value));
        }
    } catch(const Error& error) {
        result.reason=std::string("Named discovery unavailable: ")+error.what();
        result.forms.clear();
        return result;
    }

    if(result.forms.size()==1&&std::holds_alternative<Pair>(result.forms.front().data)&&
       is_list(result.forms.front())) {
        const auto row=list(result.forms.front());
        if(row.size()==3&&word(row.front(),"assert-equal")) {
            result.single_assertion=true;
            return result;
        }
    }

    auto fallback=[&](std::string reason) {
        result.reason=std::move(reason);
        result.named.clear();result.ordered.clear();
        return std::move(result);
    };
    for(std::size_t i=0;i<result.forms.size();++i) {
        const auto& form=result.forms[i];
        if(!std::holds_alternative<Pair>(form.data)||!is_list(form))
            return fallback("Top-level executable forms can only run as a whole-file test");
        const auto row=list(form);
        if(row.size()<3||!std::holds_alternative<Symbol>(row[1].data)||
           (!word(row[0],"defn")&&!word(row[0],"def")))
            return fallback("Top-level executable forms can only run as a whole-file test");
        const auto name=symbol(row[1]);
        if(name=="def"||name=="defn"||name=="quote")
            return fallback("The test file rebinds a declaration keyword");
        if(!result.named.emplace(name,i).second)
            return fallback("Duplicate fixture or test name: "+name);
        const bool test=name.starts_with("test-");
        if(word(row[0],"def")) {
            if(test||row.size()!=3||!fixture_value(row[2]))
                return fallback("Move executable fixture setup to a zero-argument test-setup function");
        } else {
            if(row.size()<4||!is_list(row[2]))
                return fallback("Malformed fixture function definition");
            if(test) {
                if(!name_ok(name)||name.size()==5||!std::holds_alternative<Nil>(row[2].data))
                    return fallback("Named cases and setup must have a test- name and no parameters");
                if(const auto* note=std::get_if<Symbol>(&row[3].data);
                   note&&note->name().starts_with(':'))
                    return fallback("Use an untyped zero-argument definition for a named test");
                if(name!="test-setup"&&name!="test-teardown")result.ordered.emplace_back(name,i);
            }
        }
    }
    if(result.ordered.empty())return fallback("No named test definitions; run this configured file as a suite");
    return result;
}

struct Coordinates {
    std::int64_t first,last;
    bool assertion;
};
class DiagnosticIndex {
    struct File {
        const Source* source;
        std::map<std::pair<unsigned,unsigned>,Coordinates> origins;
    };
    std::map<std::string,File> files_;
    std::size_t visited_=0;

    void visit(File& file,const Value& value,unsigned depth) {
        if(depth>=128||visited_>=diagnostics_limit)return;
        ++visited_;
        const auto& where=value.origin;
        if(where&&where->source==file.source->path&&!where->previous&&
           !where->definition&&where->transformer.empty()) {
            try {
                const auto [first,last]=file.source->extent(value);
                const auto* pair=std::get_if<Pair>(&value.data);
                const bool assertion=pair&&word((*pair)->head,"assert-equal");
                auto [it,inserted]=file.origins.try_emplace({where->line,where->column},
                                                           Coordinates{first,last,assertion});
                if(!inserted&&it->second.last<last)it->second={first,last,assertion};
            } catch(const Error&) {} // no invented location for transformed/missing origin
        }
        // Traverse elements, not the recursive shape of list storage: long
        // flat list expressions must not use a C++ stack frame per element.
        if(std::holds_alternative<Pair>(value.data)) {
            const Value* next=&value;
            std::size_t remaining=diagnostics_limit-visited_;
            while(remaining--!=0) {
                if(const auto* cell=std::get_if<Pair>(&next->data)) {
                    visit(file,(*cell)->head,depth+1);
                    next=&(*cell)->tail;
                } else {
                    if(next->origin)visit(file,*next,depth+1);
                    break;
                }
            }
        }
    }

public:
    void record(const Source& source,const Value& form) {
        auto [at,inserted]=files_.try_emplace(source.path,File{&source,{}});
        if(!inserted&&at->second.source!=&source)throw Error("Ambiguous test diagnostic source");
        visit(at->second,form,0);
    }

    List location(const ConditionError& failure,std::string_view stage) const {
        const auto condition=list(failure.condition());
        if(condition.size()!=6)return {};
        const bool assertion=word(condition[1],":assertion-error");
        List first;
        for(const auto& frame:list(condition[5])) {
            if(!is_list(frame))continue;
            const auto row=list(frame);
            if(row.size()!=8)continue;
            const auto* path=std::get_if<Text>(&row[1].data);
            const auto* line=std::get_if<std::int64_t>(&row[2].data);
            const auto* col=std::get_if<std::int64_t>(&row[3].data);
            const auto* kind=std::get_if<Text>(&row[4].data);
            if(!path||!line||!col||!kind||*line<1||*col<1||
               *line>static_cast<std::int64_t>(std::numeric_limits<unsigned>::max())||
               *col>static_cast<std::int64_t>(std::numeric_limits<unsigned>::max()))continue;
            if(*kind->storage!="expression"&&*kind->storage!="call"&&*kind->storage!="tail-call")continue;
            const auto file=files_.find(*path->storage);
            if(file==files_.end())continue;
            const auto at=file->second.origins.find({static_cast<unsigned>(*line),static_cast<unsigned>(*col)});
            if(at==file->second.origins.end())continue;
            const auto& range=at->second;
            if(assertion&&range.assertion) {
                const auto* label=std::get_if<Text>(&row[0].data);
                if(label&&*label->storage=="assert-equal")
                    return {Value(List{file->first,range.first,range.last,std::string(stage)+": failing assertion"})};
            }
            if(first.empty())first.emplace_back(List{file->first,range.first,range.last,
                                                     std::string(stage)+": error location"});
            if(!assertion)break;
        }
        return first;
    }
};

class BoundedOutput final:public std::streambuf {
    static constexpr std::size_t limit=64*1024;
    std::string bytes_;
    bool truncated_=false;
protected:
    std::streamsize xsputn(const char* source,std::streamsize count) override {
        if(count<=0)return count;
        const auto accepted=std::min(static_cast<std::size_t>(count),limit-bytes_.size());
        bytes_.append(source,accepted);
        truncated_|=accepted!=static_cast<std::size_t>(count);
        return count;
    }
    int_type overflow(int_type value) override {
        if(!traits_type::eq_int_type(value,traits_type::eof())) {
            const auto ch=traits_type::to_char_type(value);
            (void)xsputn(&ch,1);
        }
        return traits_type::not_eof(value);
    }
public:
    std::string str() const {
        if(!truncated_)return bytes_;
        auto safe=bytes_;
        for(unsigned i=0;!unicode::valid(safe)&&!safe.empty()&&i<4;++i)safe.pop_back();
        return unicode::valid(safe)?safe+"\n[output truncated]\n":std::string("[output truncated]\n");
    }
};

inline Value evaluate(Runtime& runtime,const Source& source,DiagnosticIndex& index) {
    Reader reader(source.bytes,source.path);
    runtime.configure_reader(reader); // same reader and dispatch as configured full-file tests
    Value result;
    while(auto expression=reader.next()) {
        index.record(source,*expression);
        result=runtime.eval(*expression);
    }
    return result;
}

inline Value function(Environment& environment,const Value& definition,std::string_view name) {
    const auto callable=environment.get(std::string(name));
    const auto* function=std::get_if<std::shared_ptr<Function>>(&callable.data);
    if(!function||!*function||(*function)->definition_origin!=definition.origin||
       (*function)->replacement||(*function)->macro||(*function)->operative||(*function)->symbol_macro||
       (*function)->generic||!(*function)->params.empty())
        throw Error("The configured test definition was overridden or not callable");
    return callable;
}

inline std::string render_error(std::string message) {
    constexpr std::size_t limit=32000;
    if(message.size()<=limit)return message;
    auto end=limit;
    while(end&&(static_cast<unsigned char>(message[end])&0xc0)==0x80)--end;
    message.resize(end);
    return message+"\n[error truncated]";
}

} // namespace editor_test_detail

// Paths/bytes are read from the authenticated configured graph, not the
// current editor selection. IDs are stable across line/byte offsets changes.
// Return {rows (id,name,path,first-byte,end-byte,mode), notes (path,reason)}.
inline List editor_test_explorer_discover(const List& tests) {
    using namespace editor_test_detail;
    std::size_t total=0;
    std::set<std::string> paths;
    const auto sources=snapshots(tests,total,paths);
    List rows,notes;
    for(const auto& source:sources) {
        auto fixture=inspect(source);
        if(rows.size()+std::max<std::size_t>(1,fixture.ordered.size())>case_limit)
            throw Error("The configured test list exceeds 512 cases");
        if(fixture.single_assertion) {
            const auto [first,last]=source.extent(fixture.forms.front());
            rows.emplace_back(List{source.path+":#assert-equal",source.basename()+" assertion",
                         source.path,first,last,std::string("case")});
        } else if(!fixture.ordered.empty()) {
            for(const auto& [name,index]:fixture.ordered) {
                const auto [first,last]=source.extent(list(fixture.forms[index])[1]);
                rows.emplace_back(List{source.path+":"+name,name,source.path,first,last,std::string("case")});
            }
        } else {
            const auto range=fixture.forms.empty()?std::pair<std::int64_t,std::int64_t>{0,0}:
                              source.extent(fixture.forms.front());
            rows.emplace_back(List{source.path+":#suite",source.basename()+" (whole file)",source.path,
                         range.first,range.second,std::string("suite")});
            notes.emplace_back(List{source.path,fixture.reason});
        }
    }
    return {Value(std::move(rows)),Value(std::move(notes))};
}

// Run exactly one fresh case (or the explicitly labeled legacy file). The
// caller supplies the same project runtime installation as host-test.
inline List editor_test_explorer_run(const List& prelude,const List& tests,std::string_view id,
                                      const std::function<void(Runtime&)>& install) {
    using namespace editor_test_detail;
    std::size_t total=0;
    std::set<std::string> paths;
    const auto libraries=snapshots(prelude,total,paths);
    const auto suites=snapshots(tests,total,paths);
    if(libraries.size()+suites.size()>file_limit)throw Error("The configured test graph has too many files");
    const auto split=id.find(':');
    if(split==std::string_view::npos||id.size()>330)throw Error("Invalid configured test ID");
    auto source=std::find_if(suites.begin(),suites.end(),[&](const auto& item){
        return item.path==id.substr(0,split);
    });
    if(source==suites.end())throw Error("This configured test file was removed or moved");
    const std::string selected(id.substr(split+1));
    const auto fixture=inspect(*source);
    const bool suite=selected=="#suite"&&!fixture.single_assertion&&fixture.ordered.empty();
    const bool one_assertion=selected=="#assert-equal"&&fixture.single_assertion;
    const bool named=std::any_of(fixture.ordered.begin(),fixture.ordered.end(),
                                 [&](const auto& entry){return entry.first==selected;});
    if(!suite&&!one_assertion&&!named)
        throw Error("This test no longer exists in its previous form; refresh Test Explorer");
    DiagnosticIndex diagnostics;
    BoundedOutput scratch;
    std::istringstream input;
    std::ostream output(&scratch);
    Runtime runtime(input,output);
    auto& environment=NativePairTraceAccess::top_level(runtime);
    std::string stage="Project prelude",failure_text;
    List locations;
    Value result;
    auto guarded=[&](auto&& run) {
        try {
            run();
            return true;
        } catch(const ConditionError& error) {
            for(auto& location:diagnostics.location(error,stage))locations.push_back(std::move(location));
            if(!failure_text.empty())failure_text+='\n';
            failure_text+=stage+": "+render_error(error.what());
        } catch(const std::bad_alloc&) {
            throw;
        } catch(const std::exception& error) {
            if(!failure_text.empty())failure_text+='\n';
            failure_text+=stage+": "+render_error(error.what());
        }
        return false;
    };
    if(guarded([&]{
        if(install)install(runtime);
        for(const auto& library:libraries)(void)evaluate(runtime,library,diagnostics);
    })) {
        if(suite||one_assertion) {
            stage=suite?"Configured suite":"Assertion";
            (void)guarded([&]{result=evaluate(runtime,*source,diagnostics);});
        } else {
            stage="Fixture declarations";
            if(guarded([&]{
                native_pair::require_unshadowed_managed_syntax(environment,"def","Fixture def is shadowed");
                native_pair::require_unshadowed_managed_syntax(environment,"defn","Fixture defn is shadowed");
                for(std::size_t i=0;i<fixture.forms.size();++i) {
                    const auto& form=fixture.forms[i];
                    const auto name=symbol(list(form)[1]);
                    if(name.starts_with("test-")&&name!="test-setup"&&name!="test-teardown"&&name!=selected)
                        continue;
                    diagnostics.record(*source,form);
                    (void)runtime.eval(form);
                }
            })) {
                auto invoke=[&](std::string_view name) {
                    const auto& definition=fixture.forms.at(fixture.named.at(std::string(name)));
                    return runtime.invoke(function(environment,definition,name),{},environment,definition.origin);
                };
                stage="Test setup";
                const auto setup=fixture.named.contains("test-setup");
                if(!setup||guarded([&]{(void)invoke("test-setup");})) {
                    stage=selected;
                    (void)guarded([&]{result=invoke(selected);});
                    if(fixture.named.contains("test-teardown")) {
                        stage="Test teardown";
                        (void)guarded([&]{(void)invoke("test-teardown");});
                    }
                }
            }
        }
    }
    const auto passed=failure_text.empty();
    auto message=scratch.str();
    if(!message.empty()&&message.back()!='\n')message+='\n';
    message+=passed?render_error(repr(result)):failure_text;
    return {passed,std::move(message),Value(std::move(locations))};
}
} // namespace lisp
