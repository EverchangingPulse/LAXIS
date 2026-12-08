#pragma once
#include "lisp.hpp"

namespace laxis::native::artifact {
inline const lisp::Value& original_studio_memory_report() {
    static const auto declaration=lisp::read_one(R"LAXIS((defn ide-memory-report ()
  (try (let ((m (device-call "memory-info")))
    (text+ "Java heap in use: " (/ (at m 0) 1048576) " MiB\nJava heap limit: " (/ (at m 1) 1048576)
      " MiB\nNative heap allocated: " (/ (at m 2) 1048576) " MiB\nProcess PSS: " (/ (at m 3) 1048576)
      " MiB\nSystem memory available: " (/ (at m 4) 1048576) " MiB\nSystem low memory: " (if (at m 5) "yes" "no")
      "\n\nFigures overlap. Android can reclaim the app before the heap limit."))
    (catch error c (text+ "Memory information is unavailable: " (ex-message c))))))LAXIS");
    return declaration;
}
}
