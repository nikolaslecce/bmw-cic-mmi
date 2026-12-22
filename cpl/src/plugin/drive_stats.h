/* Drive stats for the Car data page: the top GPS speed and the time moving since the plugin started.
 * Pure logic, header-only, no libc (C99 for the host test, C++ in the plugin). Fed with the GPS speed in cm/s.
 *   top     a new top needs two valid samples in a row above the old one; the lower of the two is kept (one-sample
 *           spikes are ignored); reversing (negative) is not a top
 *   moving  the gap since the previous sample (at most DS_GAP_MAX_MS) counts while the valid speed is above
 *           DS_MOVING_CMS (either direction) */
#ifndef CPL_DRIVE_STATS_H
#define CPL_DRIVE_STATS_H
#include "car_data.h"

enum { DS_MOVING_CMS = 100, DS_GAP_MAX_MS = 2000 };
struct DriveStats {
    long last_ms;             /* time of the previous sample */
    int have_last;
    int top_cms;              /* 0: none yet */
    int pend_cms;             /* the previous sample, when it was valid and above the top (0 otherwise) */
    unsigned long moving_ms;
};
static inline void ds_reset(struct DriveStats* s) {
    s->last_ms = 0; s->have_last = 0; s->top_cms = 0; s->pend_cms = 0; s->moving_ms = 0;
}
static inline void ds_feed(struct DriveStats* s, long now_ms, int speed_cms, int valid) {
    int a = speed_cms < 0 ? -speed_cms : speed_cms;
    if (valid && a > DS_MOVING_CMS && s->have_last) {
        long dt = now_ms - s->last_ms;
        if (dt < 0) dt = 0;
        if (dt > DS_GAP_MAX_MS) dt = DS_GAP_MAX_MS;
        s->moving_ms += (unsigned long)dt;
    }
    s->last_ms = now_ms; s->have_last = 1;
    if (valid && speed_cms > s->top_cms) {
        if (s->pend_cms) {
            s->top_cms = s->pend_cms < speed_cms ? s->pend_cms : speed_cms;
            s->pend_cms = speed_cms > s->top_cms ? speed_cms : 0;
        } else s->pend_cms = speed_cms;
    } else s->pend_cms = 0;
}
static inline unsigned ds_put(char* out, unsigned n, unsigned cap, const char* t) {
    while (*t && n + 1 < cap) out[n++] = *t++;
    return n;
}
static inline unsigned ds_put_u(char* out, unsigned n, unsigned cap, unsigned long v) {
    char d[12]; unsigned k = 0;
    do { unsigned long q = car_udiv(v, 10); d[k++] = (char)('0' + (v - q * 10)); v = q; } while (v && k < sizeof d);
    while (k && n + 1 < cap) out[n++] = d[--k];
    return n;
}
/* "Top 87 mph · moving 23 min" (km/h when metric), "Top -- · moving 0 min" before a top; returns the length. */
static inline unsigned ds_text(const struct DriveStats* s, int metric, char* out, unsigned cap) {
    unsigned n = 0;
    if (!cap) return 0;
    n = ds_put(out, n, cap, "Top ");
    if (s->top_cms > 0) {
        unsigned long c = (unsigned long)s->top_cms;
        n = ds_put_u(out, n, cap, metric ? car_udiv(c * 36UL + 500UL, 1000UL) : car_udiv(c * 2237UL + 50000UL, 100000UL));
        n = ds_put(out, n, cap, metric ? " km/h" : " mph");
    } else n = ds_put(out, n, cap, "--");
    n = ds_put(out, n, cap, " \xC2\xB7 moving ");
    n = ds_put_u(out, n, cap, car_udiv(s->moving_ms, 60000UL));
    n = ds_put(out, n, cap, " min");
    out[n] = 0;
    return n;
}
#endif
