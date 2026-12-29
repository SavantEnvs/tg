// Binary decoders: WKB (+index), hex-WKB, geobin, and the geobin fast-path accessors.
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 1) return -1;
    enum tg_index ix = (enum tg_index)((data[0] >> 1) & 3);
    const uint8_t *p = data + 1;
    size_t n = size - 1;
    struct tg_geom *gs[3];
    gs[0] = tg_parse_wkb_ix(p, n, ix);
    gs[1] = tg_parse_geobin_ix(p, n, ix);
    gs[2] = tg_parse_hexn_ix((const char *)p, n, ix);
    for (int i = 0; i < 3; i++) {
        if (!tg_geom_error(gs[i])) {
            write_all(gs[i]);
            walk(gs[i], 0);
        }
        tg_geom_free(gs[i]);
    }
    double mn[4], mx[4];
    (void)tg_geobin_fullrect(p, n, mn, mx);
    (void)tg_geobin_rect(p, n);
    (void)tg_geobin_point(p, n);
    return 0;
}
