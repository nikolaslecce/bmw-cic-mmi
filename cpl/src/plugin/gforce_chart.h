#ifndef CPL_GFORCE_CHART_H
#define CPL_GFORCE_CHART_H
/* The Performance page's chart, a test: one bar a second, the hardest g-force (sideways and brake / accel together) of
 * that second in hundredths of g, for the last GCH_N seconds.
 *
 * BMW's chart (HmiMain's CPeerL6Chart) draws nothing at all while its table has fewer rows than the x axis is long, and no
 * bar for a value above the y axis: so a table always has GCH_N rows, and a second not there yet is GCH_NONE. The bars
 * fill from the left; then they move along.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (car_udiv).
 * Host tests: bmw-cic-mmi-notes/tests/gforce_views_test.c. */
#include "gforce.h"

/* The x and y axis' ends, as CPPlugin.xml's chart has them; HmiMain draws in 560 pixels: 7 a bar. GCH_GAP_MS: without
 * readings for this long (no page open) the chart starts over. */
enum { GCH_N = 80, GCH_TOP = 60, GCH_NONE = 999, GCH_MS = 1000, GCH_GAP_MS = 5000 };

struct GChart {
    unsigned char v[GCH_N]; int n;     /* the bars, the oldest first; 255: no value in that second */
    long at, fed; int timed;           /* when the second began, and the newest reading */
    int most, now;                     /* the second's highest and the newest, in hundredths of g; -1 none */
};

static inline void gch_reset(struct GChart* c) { c->n = 0; c->timed = 0; c->at = c->fed = 0; c->most = c->now = -1; }
/* sqrt(lat^2 + lon^2) in the signal's units; each up to 2048. */
static inline int gch_total(int lat, int lon) {
    unsigned long s = (unsigned long)((long)lat * lat + (long)lon * lon);
    int r = 0;
    for (int bit = 2048; bit; bit >>= 1)
        if ((unsigned long)(r + bit) * (unsigned long)(r + bit) <= s) r += bit;
    return r;
}
/* A reading. 1: the table has changed: a second is over, there is a new bar, or it starts over. */
static inline int gch_feed(struct GChart* c, long now, int lat, int lon, int have) {
    int done = 0;
    if (c->timed && now - c->fed >= GCH_GAP_MS) { gch_reset(c); done = 1; }
    c->fed = now;
    if (!c->timed) { c->timed = 1; c->at = now; if (!c->n) c->most = -1; }
    else if (now - c->at >= GCH_MS) {
        if (c->n == GCH_N) { for (int i = 1; i < GCH_N; ++i) c->v[i - 1] = c->v[i]; --c->n; }
        c->v[c->n++] = (unsigned char)(c->most < 0 ? 255 : c->most > GCH_TOP ? GCH_TOP : c->most);
        c->at = now - c->at >= 2 * GCH_MS ? now : c->at + GCH_MS;
        c->most = -1; done = 1;
    }
    c->now = have ? (int)gf_cg(gch_total(lat, lon)) : -1;
    if (c->now > c->most) c->most = c->now;
    return done;
}
/* The table's row i: what the chart is given. */
static inline unsigned gch_cell(const struct GChart* c, int i) { return i >= c->n || c->v[i] == 255 ? GCH_NONE : c->v[i]; }
static inline unsigned gch_put_cg(char* b, unsigned n, unsigned cap, int cg) {
    char d[8]; unsigned w = (unsigned)car_udiv((unsigned long)cg, 100), f = (unsigned)cg - w * 100, k = 0;
    unsigned t = (unsigned)car_udiv(f, 10);
    d[k++] = (char)('0' + (w > 9 ? 9 : w)); d[k++] = '.'; d[k++] = (char)('0' + t); d[k++] = (char)('0' + f - t * 10); d[k] = 0;
    return gf_put(b, gf_put(b, n, cap, d), cap, " g");
}
/* "G-force 0.25 g · highest bar 0.41 g"; always 0-terminated. */
static inline unsigned gch_text(const struct GChart* c, char* b, unsigned cap) {
    unsigned n = 0; int top = -1;
    if (!cap) return 0;
    for (int i = 0; i < c->n; ++i) if (c->v[i] != 255 && c->v[i] > top) top = c->v[i];
    n = gf_put(b, n, cap, "G-force ");
    if (c->now < 0) n = gf_put(b, n, cap, "--");
    else n = gch_put_cg(b, n, cap, c->now);
    if (top >= 0) { n = gf_put(b, n, cap, CAR_SEP "highest bar "); n = gch_put_cg(b, n, cap, top); }
    b[n] = 0;
    return n;
}

#endif
