#pragma once
#include "module-set.hpp"

namespace laxis::aot {
using ResolveSource = std::function<lisp::HostLoadSource(const std::string&)>;
Sources collect_sources(const std::string& entry,lisp::HostLoadSource source,const ResolveSource& resolve);
std::string compile_file(const std::string& entry,lisp::HostLoadSource source,const ResolveSource& resolve);
lisp::Value load_file(lisp::Runtime& target,const std::string& entry,lisp::HostLoadSource source,
                      const ResolveSource& resolve,std::string_view bytes);
}
