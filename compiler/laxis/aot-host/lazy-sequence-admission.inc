bool original_pure_initializer(const Value& source) {
    static const auto definitions=list(read_one(R"LAXIS((
        (defclass EGraph () (nodes parents revision limit))
        (defclass ControlProcedure () (implementation))
        (def %lazy-list-class (class '%lazy-list nil '(promise)))
        (def %lazy-array-class (class '%lazy-array nil '(elements force)))
        (def %wiki-tables nil)
        (def %lazy-matrix-class (class '%lazy-matrix nil '(left right rows cols entries)))
        (defmacro delay (expression) (hygienic-quote (make-promise (fn () ,expression))))
        (defmacro delay-force (expression) (hygienic-quote (%make-forward-promise (fn () ,expression))))
    ))LAXIS"));
    return std::find(definitions.begin(),definitions.end(),source)!=definitions.end();
}

std::vector<Verified> authenticate_pure_initializer(const Form& form,const Value& encoded) {
    const auto bytes=octets(encoded);
    const auto magic=native::artifact::mixed_module_magic;
    if (!native::artifact::has_magic(bytes,magic)) throw Error("expected pure declaration record");
    auto header=std::span<const std::uint8_t>(bytes).subspan(magic.size());
    const auto size=native::artifact::take_u32(header);
    if (native::artifact::take_u32(header)!=1 || size!=form.text.size() || size>header.size() ||
        std::string_view(reinterpret_cast<const char*>(header.data()),size)!=form.text)
        throw Error("pure declaration source differs from the original");
    header=header.subspan(size);
    auto init=native::artifact::module_initializer(form.ast);
    if (!init || init->native_value_factory || init->method ||
        native::artifact::take_u32(header)!=static_cast<std::uint32_t>(
            native::artifact::ModuleItem{form.ast,init}.record()))
        throw Error("invalid pure declaration record");
    if (init->native_transformer) {
        auto prepared=native::verify_pair_file_artifact(bytes);
        if (prepared.size()!=1 || prepared.front().source!=form.ast || !prepared.front().initializer ||
            !prepared.front().initializer->native_transformer)
            throw Error("invalid prepared native transformer declaration");
        return prepared;
    }
    if (!header.empty()) throw Error("unexpected inert declaration code");
    return {{form.ast,{},std::move(init)}};
}

bool original_lazy_sequence(const Value& source,std::set<std::string>& members) {
    static const auto definitions=list(read_one(R"LAXIS((
        (defn lazy-list (thunk) (new %lazy-list-class (make-promise thunk)))
        (defn lazy-list? (value) (if (object? value) (eq? (class-of value) %lazy-list-class) false))
        (defn take (n xs) (if (lazy-list? xs) (lazy-take-step n xs nil) (take-step n xs nil)))
        (defn take-step (n xs acc)
            (if (< n 1) (reverse acc)
                (if (null? xs) (reverse acc) (take-step (- n 1) (cdr xs) (cons (car xs) acc)))))
        (defn lazy-take-step (n xs acc)
            (if (< n 1) (reverse acc)
                (if (lazy-list? xs)
                    (let ((node (force (raw-slot xs 'promise))))
                        (if (null? node) (reverse acc)
                            (let ((next-acc (cons (car node) acc)))
                                (if (= n 1) (reverse next-acc)
                                    (lazy-take-step (- n 1) (cdr node) next-acc)))))
                    (take-step n xs acc))))
    ))LAXIS"));
    const auto match=std::find(definitions.begin(),definitions.end(),source);
    if (match==definitions.end()) return false;
    const auto index=std::distance(definitions.begin(),match);
    if (index<=1) members={"%lazy-list-class"};
    if (index==2) members={"lazy-list?","lazy-take-step","take-step"};
    if (index==4) members={"lazy-list?","take-step"};
    return true;
}

// A small checked expression surface for the already installed Promise library.
bool bounded_promise_expression(const Value& source) {
    unsigned nodes=0;
    bool seen=false;
    const auto visit=[&](auto&& self,const Value& value,unsigned depth)->bool {
        if (depth>=24 || ++nodes>160) return false;
        if (std::holds_alternative<Nil>(value.data) || std::holds_alternative<Unit>(value.data) ||
            std::holds_alternative<bool>(value.data) || std::holds_alternative<std::int64_t>(value.data) ||
            std::holds_alternative<Text>(value.data)) return true;
        if (!std::holds_alternative<Pair>(value.data) || !is_list(value)) return false;
        const auto form=list(value);
        if (!sequence_name(form.front())) return false;
        const auto name=symbol(form.front());
        if (name=="fn")
            return form.size()==3 && std::holds_alternative<Nil>(form[1].data) && self(self,form[2],depth+1);
        if (name=="force" || name=="make-promise" || name=="%make-forward-promise" || name=="force-with-budget") {
            if (form.size()!=(name=="force-with-budget" ? 3u : 2u)) return false;
            seen=true;
        } else if (name=="semaphore") {
            if (form.size()!=2) return false;
        } else if (name=="do") {
            if (form.size()<2 || form.size()>5) return false;
        } else return false;
        return std::all_of(form.begin()+1,form.end(),[&](const auto& item) { return self(self,item,depth+1); });
    };
    return headed(source,"do") && visit(visit,source,0) && seen;
}
