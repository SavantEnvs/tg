// Auto-detecting parser (GeoJSON/WKT/WKB/hex) + every writer + accessors.
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    struct tg_geom *g = tg_parse(data, size);
    if (!tg_geom_error(g)) {
        write_all(g);
        walk(g, 0);
        (void)tg_geom_intersects(g, g);
        (void)tg_geom_covers(g, g);
    }
    tg_geom_free(g);
    return 0;
}
