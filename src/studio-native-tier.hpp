#pragma once
#include "port-files.hpp"
#include <algorithm>
#include <condition_variable>
#include <deque>
#include <list>
#include <mutex>
#include <sstream>
#include <thread>

namespace lisp {

// One in-process queue, bounded history, and no access to the live IDE or
// project filesystem. A result is usable only under its exact definition key.
class StudioNativeTier {
    struct Image {
        std::istringstream input;
        std::ostringstream output;
        Runtime runtime{input,output};
        Value entry;
        std::mutex call;
    };
    struct Request { std::string source, name; };
    struct State {
        std::mutex mutex;
        std::condition_variable wake;
        std::deque<Request> pending;
        std::string running;
        std::list<std::pair<std::string,std::shared_ptr<Image>>> results;
        bool stopping=false;
    };
    std::shared_ptr<State> state_=std::make_shared<State>();

    static std::shared_ptr<Image> build(const Request& job) {
        const HostLoadSource snapshot{job.source,"<studio-native-definition>"};
        auto no_imports=[](const std::string&)->HostLoadSource { throw Error("Studio native leaf cannot import files"); };
        const auto bytes=laxis::aot::compile_file("<entry>",snapshot,no_imports);
        auto image=std::make_shared<Image>();
        laxis::aot::load_file(image->runtime,"<entry>",snapshot,no_imports,bytes);
        image->entry=image->runtime.eval(Symbol{job.name});
        const auto* fn=std::get_if<std::shared_ptr<Function>>(&image->entry.data);
        if (!fn || !*fn || !(*fn)->native) throw Error("Studio native leaf did not activate machine code");
        return image;
    }
    static void worker(std::shared_ptr<State> state) {
        for (;;) {
            Request job;
            {
                std::unique_lock lock(state->mutex);
                state->wake.wait(lock,[&]{return state->stopping || !state->pending.empty();});
                if (state->stopping) return;
                job=std::move(state->pending.front());
                state->pending.pop_front();
                state->running=job.source;
            }
            std::shared_ptr<Image> image;
            try { image=build(job); } catch (const std::exception&) {}
            {
                std::lock_guard lock(state->mutex);
                state->running.clear();
                if (state->stopping) return;
                state->results.emplace_front(std::move(job.source),std::move(image));
                if (state->results.size()>12) state->results.pop_back();
            }
        }
    }

public:
    StudioNativeTier() { std::thread(worker,state_).detach(); }
    StudioNativeTier(const StudioNativeTier&)=delete;
    StudioNativeTier& operator=(const StudioNativeTier&)=delete;
    ~StudioNativeTier() {
        std::lock_guard lock(state_->mutex);
        state_->stopping=true;
        state_->wake.notify_one();
    }
    void submit(std::deque<std::pair<std::string,std::string>> definitions) {
        std::lock_guard lock(state_->mutex);
        state_->pending.clear();
        for (auto& [source,name]:definitions) {
            if (source==state_->running) continue;
            const auto prior=std::find_if(state_->results.begin(),state_->results.end(),
                [&](const auto& entry){return entry.first==source;});
            if (prior!=state_->results.end()) {
                state_->results.splice(state_->results.begin(),state_->results,prior);
            } else if (state_->pending.size()<4) {
                state_->pending.push_back({std::move(source),std::move(name)});
            }
        }
        state_->wake.notify_one();
    }

    std::optional<Value> run(const std::string& definition,const List& args) {
        std::shared_ptr<Image> image;
        {
            std::unique_lock lock(state_->mutex,std::try_to_lock);
            if (!lock) return {};
            for (const auto& [key,loaded]:state_->results)
                if (key==definition) { image=loaded; break; }
        }
        if (!image) return {};
        std::unique_lock lock(image->call,std::try_to_lock);
        if (!lock) return {};
        // This tier is only for pure integer leaves. An unexpected compiler
        // or activation failure can safely fall back without replaying effects.
        try {
            List form{image->entry};
            form.insert(form.end(),args.begin(),args.end());
            auto value=image->runtime.eval(std::move(form));
            if (std::holds_alternative<std::int64_t>(value.data)) return value;
        } catch (const std::exception&) {}
        return {};
    }
};
}
