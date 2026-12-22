#ifndef CPL_SPEED_CHART_H
#define CPL_SPEED_CHART_H
/* The Performance page's speed chart: the last 80 seconds in mph, 16 bars of 5 seconds. A bar is the speed at the end of
 * its 5 seconds; the newest one follows the speed. The bars fill from the left, then move along.
 *
 * 16 bars and an axis from 0, as BMW's chart needs them: tires.h. A bar not there yet is SCH_NONE, which draws none.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (car_udiv).
 * Host tests: bmw-cic-mmi-notes/tests/speed_chart_test.c. */
#include "gforce.h"

/* SCH_N, SCH_TOP: the axes' ends in CPPlugin.xml. SCH_GAP_MS: without readings for this long (no page open) it starts over. */
enum { SCH_N = 16, SCH_TOP = 100, SCH_NONE = 999, SCH_MS = 5000, SCH_GAP_MS = 5000, SCH_NO = 255 };

/* All 0 is a good start. v: each bar in mph, SCH_NO for no value; top: the highest in its 5 seconds. */
struct SChart { unsigned char v[SCH_N], top[SCH_N]; int n; long at, fed; };

static inline unsigned sch_mph(long cms) {
    unsigned long m = cms <= 0 ? 0 : car_udiv((unsigned long)cms * 1000UL + 22352UL, 44704UL);
    return m > 254 ? 254 : (unsigned)m;
}
/* A reading (cm/s; have 0: none). 1: the chart has changed. */
static inline int sch_feed(struct SChart* c, long now, long cms, int have) {
    unsigned v = have ? sch_mph(cms) : (unsigned)SCH_NO;
    int fresh = 0, i;
    if (c->n && now - c->fed >= SCH_GAP_MS) c->n = 0;
    c->fed = now;
    if (!c->n) { fresh = 1; c->at = now; }
    else if (now - c->at >= SCH_MS) { fresh = 1; c->at = now - c->at >= 2 * SCH_MS ? now : c->at + SCH_MS; }
    if (fresh) {
        if (c->n == SCH_N) { for (i = 1; i < SCH_N; ++i) { c->v[i - 1] = c->v[i]; c->top[i - 1] = c->top[i]; } --c->n; }
        c->v[c->n] = SCH_NO; c->top[c->n] = 0; ++c->n;
    }
    i = c->n - 1;
    if (have && v > c->top[i]) c->top[i] = (unsigned char)v;
    if (c->v[i] == v && !fresh) return 0;
    c->v[i] = (unsigned char)v;
    return 1;
}
/* The chart's row i. */
static inline unsigned sch_cell(const struct SChart* c, int i) {
    return i >= c->n || c->v[i] == SCH_NO ? SCH_NONE : c->v[i] > SCH_TOP ? SCH_TOP : c->v[i];
}
static inline unsigned sch_put(char* b, unsigned n, unsigned cap, unsigned v) {
    struct CarOut o; o.p = b; o.n = n; o.cap = cap;
    car_num(&o, v); car_put(&o, " mph");
    return o.n;
}
/* "43 mph · highest 52 mph" (in the bars shown); "Speed --". */
static inline unsigned sch_text(const struct SChart* c, char* b, unsigned cap) {
    unsigned n = 0, top = 0;
    if (!cap) return 0;
    if (!c->n || c->v[c->n - 1] == SCH_NO) n = gf_put(b, 0, cap, "Speed --");
    else {
        for (int i = 0; i < c->n; ++i) if (c->top[i] > top) top = c->top[i];
        n = sch_put(b, 0, cap, c->v[c->n - 1]); n = gf_put(b, n, cap, CAR_SEP "highest "); n = sch_put(b, n, cap, top);
    }
    b[n] = 0;
    return n;
}

#endif
