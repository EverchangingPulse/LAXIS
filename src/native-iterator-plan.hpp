#pragma once
#include "managed-sink.hpp"

namespace lisp::native_pair {
enum IteratorSlot : unsigned { Cursor, Empty, Present, Element, Tail, Assign, Result, IteratorSlots };
struct IteratorBodySource {
    Value source;
    std::string capture;
    std::array<List,IteratorSlots> paths;
};

// Parse the same source for AOT verification and exact runtime error ancestry.
inline IteratorBodySource inspect_iterator_body(const Value& source) {
    const auto named=[](const Value& value,std::string_view expected) {
        const auto* id=std::get_if<Symbol>(&value.data);
        return id && !id->lexical_context && id->name()==expected;
    };
    const auto form=[](const Value& value,std::size_t count) -> List {
        auto parts=list(value);
        if (parts.size()!=count) throw Error("unsupported native iterator body");
        return parts;
    };
    const auto require=[&](bool condition) {
        if (!condition) throw Error("unsupported native iterator body");
    };
    const auto closure=form(source,3);
    const auto branch=form(closure[2],4);
    const auto test=form(branch[1],2);
    const auto done=form(branch[2],3);
    const auto more=form(branch[3],4);
    const auto declarations=form(more[1],1);
    const auto binder=form(declarations[0],2);
    const auto get=form(binder[1],2);
    const auto assign=form(more[2],3);
    const auto drop=form(assign[2],2);
    const auto next=form(more[3],3);
    require(named(closure[0],"fn") && std::holds_alternative<Nil>(closure[1].data) &&
            named(branch[0],"if") && named(test[0],"null?") && named(test[1],"xs") &&
            named(done[0],"values") && done[1]==Value(false) && done[2]==Value(Unit{}) &&
            named(more[0],"let") && named(binder[0],"v") &&
            named(get[0],"car") && named(get[1],"xs") &&
            named(assign[0],"set") && named(assign[1],"xs") &&
            named(drop[0],"cdr") && named(drop[1],"xs") &&
            named(next[0],"values") && next[1]==Value(true) && named(next[2],"v"));

    IteratorBodySource exact;
    exact.source=source;
    exact.capture="xs";
    exact.paths[Empty]={closure[2],branch[1]};
    exact.paths[Element]={branch[3],binder[1]};
    exact.paths[Tail]={branch[3],more[2],assign[2]};
    exact.paths[Assign]={branch[3],more[2]};

    return exact;
}

// The verified body has one fixed, source-proven mutable cursor protocol.
inline laxis::native::PairProgram emit_iterator_body(const IteratorBodySource&) {
    laxis::native::PairMachineSink sink;
    using laxis::native::PairThunk;
    const auto target=[&](unsigned slot) {sink.frame();sink.argument(1,slot);};
    const auto unary=[&](PairThunk operation,unsigned out,unsigned input) {
        target(out);sink.argument(2,input);sink.call(operation);
    };
    const auto scalar=[&](unsigned slot,unsigned kind,unsigned value) {
        target(slot);sink.argument(2,kind);sink.argument(3,value);sink.call(PairThunk::Scalar);
    };
    const auto values=[&] {
        target(Result);
        sink.data(std::string{static_cast<char>(Present),static_cast<char>(Element)});
        sink.argument(3,2);
        sink.call(PairThunk::List);
    };
    unary(PairThunk::IsNull,Empty,Cursor);
    const auto nonempty=sink.false_branch(Empty);
    scalar(Present,2,false);
    scalar(Element,3,0);
    values();
    const auto done_jump=sink.jump();
    sink.bind(nonempty);
    unary(PairThunk::Car,Element,Cursor);
    unary(PairThunk::Cdr,Tail,Cursor);
    unary(PairThunk::Copy,Assign,Tail);
    scalar(Present,2,true);
    values();
    sink.bind(done_jump);
    return sink.finish(IteratorSlots,Result,0,0);
}

inline std::optional<IteratorBodySource> inspect_iterator_factory(const Value& signature,const Value& source) {
    if (!std::holds_alternative<Pair>(source.data) || !std::holds_alternative<Pair>(signature.data))
        return std::nullopt;
    try {
        const auto params=list(signature), body=list(source);
        if (params.size()!=1 || body.size()!=4 || body[0]!=Value(Symbol{"if"}) ||
            body[1]!=Value(List{Symbol{"list?"},params[0]}) ||
            !std::holds_alternative<Pair>(body[3].data))
            return std::nullopt;
        const auto failure=list(body[3]);
        if (failure.size()!=2 || failure[0]!=Value(Symbol{"error"}) ||
            !std::holds_alternative<Text>(failure[1].data))
            return std::nullopt;
        auto closure=inspect_iterator_body(body[2]);
        if (params[0]!=Value(Symbol{closure.capture})) return std::nullopt;
        return closure;
    } catch (const Error&) {
        return std::nullopt;
    }
}
}
