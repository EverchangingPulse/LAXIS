#pragma once

// Interpreter probes with no Runtime/TraceScope layout or public ABI change.
// Enabled only on the owning debugger thread and for its one Runtime.
#include "lisp.hpp"
#include <exception>

namespace lisp::editor_debug_hook {
struct Interrupted {}; // intentionally not a Lisp condition or std::exception

struct Observer {
    Runtime& runtime;
    explicit Observer(Runtime& runtime):runtime(runtime){}
    virtual ~Observer()=default;
    virtual void push(const void* eval_scope)=0;
    virtual void pop(const void* eval_scope) noexcept=0;
    virtual void before(const void* eval_scope,const Value& form,const Environment& env)=0;
    virtual void enter(const void* eval_scope,const Function& function,const Value& call,
                       const Environment& env)=0;
    virtual void returned(const void* eval_scope)=0;
};

inline thread_local Observer* current=nullptr;
inline Observer* for_runtime(Runtime& runtime) noexcept {
    return current && &current->runtime==&runtime ? current : nullptr;
}

class Install {
    Observer* previous_;
public:
    explicit Install(Observer& observer):previous_(current) { current=&observer; }
    ~Install() { current=previous_; }
    Install(const Install&)=delete;
    Install& operator=(const Install&)=delete;
};

class EvalScope {
    Observer* observer_;
    const void* key_;
public:
    EvalScope(Runtime& runtime,const void* key):observer_(for_runtime(runtime)),key_(key) {
        if(observer_)observer_->push(key_);
    }
    ~EvalScope(){if(observer_)observer_->pop(key_);}
    EvalScope(const EvalScope&)=delete;
    EvalScope& operator=(const EvalScope&)=delete;
    void returned(){if(observer_)observer_->returned(key_);}
};
} // namespace lisp::editor_debug_hook
