// Shared helpers for the tg harnesses: write a geometry in every format and walk its accessors.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../tg.h"

static void write_all(const struct tg_geom *g) {
    size_t n = tg_geom_wkt(g, NULL, 0);
    char *s = (char *)malloc(n + 1);
    tg_geom_wkt(g, s, n + 1);
    free(s);
    n = tg_geom_geojson(g, NULL, 0);
    s = (char *)malloc(n + 1);
    tg_geom_geojson(g, s, n + 1);
    free(s);
    n = tg_geom_hex(g, NULL, 0);
    s = (char *)malloc(n + 1);
    tg_geom_hex(g, s, n + 1);
    free(s);
    n = tg_geom_wkb(g, NULL, 0);
    uint8_t *b = (uint8_t *)malloc(n + 1);
    tg_geom_wkb(g, b, n);
    free(b);
    n = tg_geom_geobin(g, NULL, 0);
    b = (uint8_t *)malloc(n + 1);
    tg_geom_geobin(g, b, n);
    free(b);
}

static void walk(const struct tg_geom *g, int depth) {
    (void)tg_geom_rect(g);
    (void)tg_geom_is_empty(g);
    (void)tg_geom_dims(g);
    (void)tg_geom_memsize(g);
    (void)tg_geom_extra_json(g);
    double mn[4], mx[4];
    tg_geom_fullrect(g, mn, mx);
    switch (tg_geom_typeof(g)) {
    case TG_POINT:
        (void)tg_geom_point(g);
        break;
    case TG_LINESTRING: {
        const struct tg_line *l = tg_geom_line(g);
        (void)tg_line_length(l);
        (void)tg_line_num_points(l);
        break;
    }
    case TG_POLYGON: {
        const struct tg_poly *p = tg_geom_poly(g);
        (void)tg_ring_area(tg_poly_exterior(p));
        for (int i = 0; i < tg_poly_num_holes(p); i++)
            (void)tg_ring_perimeter(tg_poly_hole_at(p, i));
        break;
    }
    case TG_MULTIPOINT:
        for (int i = 0; i < tg_geom_num_points(g); i++) (void)tg_geom_point_at(g, i);
        break;
    case TG_MULTILINESTRING:
        for (int i = 0; i < tg_geom_num_lines(g); i++) (void)tg_geom_line_at(g, i);
        break;
    case TG_MULTIPOLYGON:
        for (int i = 0; i < tg_geom_num_polys(g); i++) (void)tg_geom_poly_at(g, i);
        break;
    case TG_GEOMETRYCOLLECTION:
        if (depth < 64)
            for (int i = 0; i < tg_geom_num_geometries(g); i++)
                walk(tg_geom_geometry_at(g, i), depth + 1);
        break;
    }
}
