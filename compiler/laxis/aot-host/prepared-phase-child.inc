// Verify child artifacts in preparation, never during native activation.
Verified authenticate_phase_child(const Verified& outer,bool lazy=false) {
    const auto sequence=list(outer.source);
    const auto definition=lazy ? [&]() -> Value {
        const auto make=list(list(list(sequence[1]).front())[1]);
        const auto lambda=list(make[2]);
        return List{Symbol{"defn"},Symbol{"%owned-lazy-transform"},lambda[1],lambda[2]};
    }() : list(list(sequence[1])[3])[2];
    Bytes bytes;
    bytes.reserve(outer.program.words.size()*4);
    for (const auto word:outer.program.words)
        for (unsigned shift=0;shift<32;shift+=8)
            bytes.push_back(static_cast<std::uint8_t>(word>>shift));
    if (outer.program.words.size()<10) throw Error("missing prepared phase instructions");
    const auto adr=outer.program.words[7];
    const auto length_instruction=outer.program.words[8];
    if ((adr&0x9f00001fU)!=0x10000002U ||
        (length_instruction&0xffe0001fU)!=0xd2800003U || outer.program.words[9]!=(lazy ? 0xd2800244U : 0xd2800264U))
        throw Error("invalid authenticated phase payload instructions");
    const auto immediate=((adr>>29)&3U)|(((adr>>5)&0x7ffffU)<<2);
    const auto displacement=static_cast<std::int64_t>(immediate)-(immediate&0x100000U ? 0x200000 : 0);
    const auto start=7*4+displacement;
    const auto length=(length_instruction>>5)&0xffffU;
    if (start<0 || length<2 || length>4096 || static_cast<std::size_t>(start)>bytes.size() ||
        length>bytes.size()-static_cast<std::size_t>(start))
        throw Error("invalid authenticated phase payload extent");
    const auto payload=std::span<const std::uint8_t>(bytes).subspan(static_cast<std::size_t>(start),length);
    const auto origin_size=static_cast<unsigned>(payload[0])+256u*payload[1];
    if (!origin_size || origin_size>=length-2) throw Error("missing authenticated phase child");
    const auto child_bytes=payload.subspan(2+origin_size);
    auto child=native::verify_pair_machine_program(child_bytes,native::artifact::magic,false);
    if (child.source!=definition || child.initializer || child.program.saved_phase_entry ||
        (lazy ? child.program.arity!=1 || child.program.dependencies!=native_pair::mask(native_pair::Primitive::Add)
              : child.program.arity!=0 || child.program.dependencies!=0))
        throw Error("phase child does not match the authenticated original definition");
    return child;
}

Value activate_phase_child(Runtime& target,Environment& root,const Value& source,const Verified& child) {
    if (closed_lazy_builder(source))
        return NativePairTraceAccess::run_authenticated_lazy_builder(target,root,source,
            [&](Runtime& runtime,Environment& lexical,const Value& lambda) {
                return NativePairTraceAccess::prepare_authenticated_lazy_transform(runtime,lexical,lambda,
                    child.source,child.program);
            });
    return NativePairTraceAccess::run_authenticated_phase_module(target,root,source,
        [&](Runtime& runtime,Environment& lexical,const Value& definition) {
            if (child.source!=definition || child.program.arity || child.program.dependencies)
                throw Error("prepared phase definition no longer matches");
            const auto forms=list(definition);
            auto value=NativePairTraceAccess::prepare_definition(runtime,forms,definition,lexical);
            const auto fn=std::get<std::shared_ptr<Function>>(value.data);
            fn->native=prepare_checked_native(*fn,child.program,lexical);
            lexical.define(symbol(forms[1]),std::move(value));
        });
}
