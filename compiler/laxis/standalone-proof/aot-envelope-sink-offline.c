#include <stdint.h>

struct spans { int64_t size, prior, units, actions, reject, words, seeds; };

int64_t laxis_aot_emit_span(struct spans *sink, int64_t tag, int64_t first, int64_t end) {
    if (sink->reject) return -1;
    if (tag == -2) {
        if (first < 0 || first > 1048576 || end != 0 || !sink->units) return -1;
        ++sink->words;
        return 0;
    }
    if (first < sink->prior || end < first || end > sink->size) return -1;
    if (tag == -1) ++sink->units;
    else if (tag == -3 && sink->units) ++sink->seeds;
    else if (tag >= 0 && tag <= 7 && sink->units) ++sink->actions;
    else return -1;
    sink->prior = end;
    return 0;
}
