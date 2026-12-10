#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int64_t laxis_reader_aot_envelope_status(const unsigned char *, int64_t);

static void check(const char *label, const unsigned char *data, int64_t n, int64_t expected) {
    int64_t result = laxis_reader_aot_envelope_status(data, n);
    if (result != expected) {
        fprintf(stderr, "%s: got %lld, expected %lld\n", label,
                (long long)result, (long long)expected);
        exit(1);
    }
}

struct spans { int64_t size, prior, units, actions, reject, words, seeds; };
extern int64_t laxis_reader_aot_envelope_project(const unsigned char *, int64_t, struct spans *);

extern int64_t laxis_reader_aot_position_equal(int64_t,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t);
extern int64_t laxis_reader_aot_words_equal(const unsigned char *,const uint32_t *,int64_t,int64_t);

int main(int argc, char **argv) {
    if (!laxis_reader_aot_position_equal(1,2,3,4,1,2,3,4) ||
            laxis_reader_aot_position_equal(0,2,3,4,1,2,3,4) ||
            laxis_reader_aot_position_equal(1,3,3,4,1,2,3,4) ||
            laxis_reader_aot_position_equal(1,2,4,4,1,2,3,4) ||
            laxis_reader_aot_position_equal(1,2,3,5,1,2,3,4) ||
            laxis_reader_aot_position_equal(-1,2,3,4,-1,2,3,4)) return 1;
    const uint32_t words[]={0x1234fedc,0x44332211};
    unsigned char octets[]={0xdc,0xfe,0x34,0x12,0x11,0x22,0x33,0x44};
    if (!laxis_reader_aot_words_equal(octets,words,0,8)) return 1;
    for (unsigned i=0;i<sizeof octets;++i) {
        octets[i]^=1;
        if (laxis_reader_aot_words_equal(octets,words,0,8)) return 1;
        octets[i]^=1;
    }

    unsigned char frame[32] = "LAXAOT1\n";
    check("null", NULL, 32, -1);
    check("negative", frame, -1, -1);
    check("oversized", frame, 4194305, -1);
    check("empty envelope", frame, 12, 0);
    check("header truncation", frame, 11, -1);
    check("trailing data", frame, 13, -4);
    frame[0] = 'Z'; check("bad prefix", frame, 12, -1); frame[0] = 'L';
    frame[7] = 0; check("missing newline", frame, 12, -1); frame[7] = '\n';
    frame[6] = '3'; check("unknown version", frame, 12, -1); frame[6] = '1';
    frame[8] = 129; check("unit bound", frame, 12, -1); frame[8] = 1;
    frame[14] = 17; check("field bound", frame, 20, -2); frame[14] = 0;
    for (int n = 12; n < 20; ++n) check("truncated unit", frame, n, -2);
    frame[16] = 129; check("legacy action bound", frame, 20, -2); frame[16] = 1;
    check("truncated action", frame, 27, -3);
    check("valid legacy action", frame, 28, 0);
    frame[24] = 1; check("truncated payload", frame, 28, -3);
    check("valid payload", frame, 29, 0);
    frame[20] = 3; check("legacy tag bound", frame, 29, -3);
    frame[6] = '2'; check("valid compact envelope", frame, 29, 0);
    struct spans compact = {29, 0, 0, 0, 0, 0, 0};
    if (laxis_reader_aot_envelope_project(frame, 29, &compact) != -6 ||
            compact.actions != 0) return 1;
    frame[20] = 8; check("compact tag bound", frame, 29, -3);
    frame[17] = 8; check("compact action bound", frame, 29, -2); frame[17] = 0;

    if (argc != 2) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    unsigned char *image = malloc(4194305);
    if (!image) return 2;
    size_t size = fread(image, 1, 4194305, f);
    int read_error = ferror(f);
    fclose(f);
    if (read_error || size < 12 || size > 4194304) return 2;
    check("actual Studio image", image, size, 0);
    check("actual image truncated", image, size - 1, -3);
    check("actual image extra byte", image, size + 1, -4);
    struct spans sink = {(int64_t)size, 0, 0, 0, 0, 0, 0};
    if (laxis_reader_aot_envelope_project(image, size, &sink) != 0 ||
            sink.units < 1 || sink.actions < 100 || sink.words < 100 || sink.prior != (int64_t)size) return 1;
    sink = (struct spans){(int64_t)size, 0, 0, 0, 1, 0, 0};
    if (laxis_reader_aot_envelope_project(image, size, &sink) != -5 ||
            sink.units != 0 || sink.actions != 0) return 1;
    free(image);
    puts("PASS: real Studio image and malformed envelope cases");
}
