/* The Performance page's (Vehicle Info) peak g, top speed, and speed and gear: pure logic and their lines, header-only.
 * A new peak or top needs two readings in a row at or above it (the lower of the two counts), so one jolt or one bad
 * sample is ignored; a lost signal breaks the pair. Both are kept until the plugin restarts.
 * No HmiMain calls. Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (car_udiv).
 * Host tests: bmw-cic-mmi-notes/tests/performance_test.c. */
#ifndef CPL_PERFORMANCE_H
#define CPL_PERFORMANCE_H
#include "car_data.h"
#include "gforce.h"

/* *max: the highest value two readings in a row reached. v: this reading, 0 when there is none. */
static inline void perf_max2(int* max, int* prev, int v) {
    int both = *prev < v ? *prev : v;
    if (both > *max) *max = both;
    *prev = v;
}

/* ---- top speed (cm/s) ---- */
struct PerfTop { int cms, prev; };
static inline void perf_top_feed(struct PerfTop* t, int cms, int valid) {
    perf_max2(&t->cms, &t->prev, valid && cms > 0 ? cms : 0);      /* reversing (negative) is no top */
}
/* "Top speed  87 mph" (km/h when metric), "Top speed  --" before there is one; its length. */
static inline unsigned perf_top_text(const struct PerfTop* t, int metric, char* out, unsigned cap) {
    struct CarOut o = {out, 0, cap};
    unsigned long c = (unsigned long)t->cms;
    if (!cap) return 0;
    car_put(&o, "Top speed  ");
    if (t->cms > 0) {
        car_num(&o, metric ? car_udiv(c * 36UL + 500UL, 1000UL) : car_udiv(c * 2237UL + 50000UL, 100000UL));
        car_put(&o, metric ? " km/h" : " mph");
    } else car_none(&o);
    out[o.n] = 0;
    return o.n;
}

/* ---- peak g (gforce.h's units) ---- */
struct PerfPeak { int side, side_prev, brake, brake_prev, seen; };
/* lat, lon: as trac_tick reads them (lon negative when braking); have: the signal has a value. */
static inline void perf_peak_feed(struct PerfPeak* p, int lat, int lon, int have) {
    if (have) p->seen = 1;
    perf_max2(&p->side, &p->side_prev, !have ? 0 : lat < 0 ? -lat : lat);
    perf_max2(&p->brake, &p->brake_prev, have && lon < 0 ? -lon : 0);
}
/* "Peak 0.41 g side · 0.38 g braking", "Peak --" before the first value; its length. */
static inline unsigned perf_peak_text(const struct PerfPeak* p, char* out, unsigned cap) {
    unsigned n = 0;
    if (!cap) return 0;
    n = gf_put(out, n, cap, "Peak ");
    if (!p->seen) n = gf_put(out, n, cap, "--");
    else {
        n = gf_put_g(out, n, cap, p->side); n = gf_put(out, n, cap, " side" CAR_SEP);
        n = gf_put_g(out, n, cap, p->brake); n = gf_put(out, n, cap, " braking");
    }
    out[n] = 0;
    return n;
}

/* ---- speed and gear ---- */
/* "34 mph · Gear 3" (km/h when the car gives no unit), "--" for a value it does not give; gear: the word; its length. */
static inline unsigned perf_speed_text(const struct CarValues* v, const char* gear, char* out, unsigned cap) {
    struct CarOut o = {out, 0, cap};
    if (!cap) return 0;
    if (v->have[CAR_SPEED]) {
        int mi = car_miles(v);
        car_num(&o, (unsigned long)(mi ? car_scale(v->v[CAR_SPEED], 15625, 251460) : car_rdiv(v->v[CAR_SPEED], 10)));
        car_put(&o, mi ? " mph" : " km/h");
    } else car_none(&o);
    car_put(&o, CAR_SEP); car_put(&o, gear); car_put(&o, " ");
    long g = v->have[CAR_GEAR] ? v->v[CAR_GEAR] : 0;
    if (g == CAR_GEAR_P) car_put(&o, "P");
    else if (g == CAR_GEAR_R) car_put(&o, "R");
    else if (g == CAR_GEAR_N) car_put(&o, "N");
    else if (g >= 1 && g <= 12) car_num(&o, (unsigned long)g);
    else car_none(&o);
    out[o.n] = 0;
    return o.n;
}
#endif
