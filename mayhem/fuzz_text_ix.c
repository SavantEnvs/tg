// Text parsers (GeoJSON, WKT) with the indexing options, then two-geometry predicates and search.
#include "fuzz_common.h"

static bool iter(const struct tg_geom *g, int idx, void *u) {
    (void)g; (void)idx; ++*(int *)u;
    return true;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    if (size < 2) return -1;
    // byte 0 selects format (bit 0) and index (bits 1-2); byte 1 is the split point.
    enum tg_index ix = (enum tg_index)((data[0] >> 1) & 3);
    int wkt = data[0] & 1;
    size_t rest = size - 2;
    size_t split = rest ? data[1] % (rest + 1) : 0;
    const char *a = (const char *)data + 2, *b = a + split;
    size_t alen = split, blen = rest - split;
    struct tg_geom *ga = wkt ? tg_parse_wktn_ix(a, alen, ix) : tg_parse_geojsonn_ix(a, alen, ix);
    struct tg_geom *gb = wkt ? tg_parse_wktn_ix(b, blen, ix) : tg_parse_geojsonn_ix(b, blen, ix);
    if (!tg_geom_error(ga)) {
        walk(ga, 0);
        int n = 0;
        tg_geom_search(ga, tg_geom_rect(ga), iter, &n);
        if (!tg_geom_error(gb)) {
            (void)tg_geom_equals(ga, gb);
            (void)tg_geom_intersects(ga, gb);
            (void)tg_geom_disjoint(ga, gb);
            (void)tg_geom_contains(ga, gb);
            (void)tg_geom_within(ga, gb);
            (void)tg_geom_covers(ga, gb);
            (void)tg_geom_coveredby(ga, gb);
            (void)tg_geom_touches(ga, gb);
            write_all(gb);
        }
        write_all(ga);
    }
    tg_geom_free(ga);
    tg_geom_free(gb);
    return 0;
}
