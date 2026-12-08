// Expose only the exact bundled library definitions; never expand or execute
// user input to obtain these references.
lisp::List lisp::NativePairTraceAccess::original_promise_definitions(Runtime& rt) {
    const auto* force=std::get_if<std::shared_ptr<Function>>(&rt.promise_force_.data);
    if (!force || !*force || !(*force)->closure)
        throw Error("missing original Promise library");
    auto& library=*(*force)->closure;
    if (!library.active || library.parent || library.get("force")!=rt.promise_force_ ||
        library.get("%promise-class")!=Value(rt.promise_class_))
        throw Error("original Promise library identity changed");

    List definitions;
    for (const auto* name:{"make-promise","%make-forward-promise","%forward-next","%forward-cycle?",
                          "%force-promise","force"}) {
        const auto binding=library.get(name);
        const auto* member=std::get_if<std::shared_ptr<Function>>(&binding.data);
        if (!member || !*member || (*member)->closure!=&library || (*member)->debug_name!=name ||
            (*member)->native || (*member)->replacement || (*member)->body.size()!=1 ||
            !(*member)->rest_parameter.empty())
            throw Error("original Promise member identity changed");
        List parameters;
        for (const auto& parameter:(*member)->params) parameters.emplace_back(Symbol{parameter});
        definitions.emplace_back(List{Symbol{"defn"},Symbol{name},std::move(parameters),(*member)->body.front()});
    }
    // This is a fixed source projection, not a live closure. Runtime checks
    // verify its four captures before any budgeted call invokes the program.
    // Authenticating it must not depend on which checked Force is installed
    // in the target after a previous module load.
    definitions.push_back(read_one(
        "(defn force-with-budget (permit promise) "
        "(if (semaphore-acquire! permit 0) "
        "(try (values true (force promise)) (finally (semaphore-release! permit))) "
        "(values false unit)))"));
    return definitions;
}
