/* The Car data page's 0-60 mph launch timer: pure logic, fed GPS speed samples (cm/s), no libc (C99 and C++).
 * Armed ("ready") after a full second stopped (under LT_MOVE_CMS with a valid fix); a run starts at the last stopped
 * sample once the speed rises past LT_MOVE_CMS and ends where the speed crosses LT_TARGET_CMS (60 mph), interpolated
 * between the two samples around it. A lost fix, falling back under LT_MOVE_CMS or LT_MAX_MS without reaching 60
 * abort the run. The lowest time is kept as the best. Host tests: bmw-cic-mmi-notes/tests/launch_timer_test.c. */
#ifndef LAUNCH_TIMER_H
#define LAUNCH_TIMER_H
#include "car_data.h"   /* car_udiv: no libc division in the plugin */

enum { LT_MOVE_CMS = 50, LT_TARGET_CMS = 2682, LT_ARM_MS = 1000, LT_MAX_MS = 30000 };
enum { LT_IDLE = 0, LT_READY = 1, LT_RUN = 2 };

struct LaunchTimer {
    int state;
    int still;          /* stopped samples are running from still_at */
    long still_at;
    long start;         /* the run: its start, the previous sample */
    long prev_at;
    int prev_spd;
    int have_prev;
    long last;          /* the last finished run (ms), -1 none */
    long best;          /* -1 none */
    long done;          /* a finished run not yet taken by lt_done, -1 none */
};

static inline void lt_reset(struct LaunchTimer* t) {
    t->state = LT_IDLE; t->still = 0; t->still_at = 0; t->start = 0;
    t->prev_at = 0; t->prev_spd = 0; t->have_prev = 0;
    t->last = -1; t->best = -1; t->done = -1;
}

static inline void lt_feed(struct LaunchTimer* t, long now, int spd, int valid) {
    if (!valid) { t->state = LT_IDLE; t->still = 0; t->have_prev = 0; return; }
    if (t->state == LT_RUN) {
        if (spd < LT_MOVE_CMS || now - t->start > LT_MAX_MS) t->state = LT_IDLE;
        else if (spd >= LT_TARGET_CMS) {
            long cross = now;
            if (t->have_prev && t->prev_spd < LT_TARGET_CMS && spd > t->prev_spd && now > t->prev_at) {
                unsigned long dt = (unsigned long)(now - t->prev_at), dv = (unsigned long)(spd - t->prev_spd);
                if (dt > 60000) dt = 60000;
                cross = t->prev_at + (long)car_udiv(dt * (unsigned long)(LT_TARGET_CMS - t->prev_spd) + (dv >> 1), dv);
            }
            long ms = cross - t->start;
            if (ms < 0) ms = 0;
            t->last = ms; t->done = ms;
            if (t->best < 0 || ms < t->best) t->best = ms;
            t->state = LT_IDLE;
        }
    } else if (t->state == LT_READY && spd >= LT_MOVE_CMS) {
        t->state = LT_RUN;
        t->start = t->have_prev ? t->prev_at : now;
    }
    if (spd < LT_MOVE_CMS) {
        if (!t->still) { t->still = 1; t->still_at = now; }
        if (t->state == LT_IDLE && now - t->still_at >= LT_ARM_MS) t->state = LT_READY;
    } else t->still = 0;
    t->prev_at = now; t->prev_spd = spd; t->have_prev = 1;
}

/* A run finished since the last call: its time (ms), once; -1 otherwise. */
static inline long lt_done(struct LaunchTimer* t) {
    long d = t->done;
    t->done = -1;
    return d;
}

static inline unsigned lt_put(char* b, unsigned n, unsigned cap, const char* s) {
    while (*s && n + 1 < cap) b[n++] = *s++;
    return n;
}
/* " 6.8 s": tenths, rounded. */
static inline unsigned lt_put_secs(char* b, unsigned n, unsigned cap, long ms) {
    unsigned long tenths = car_udiv((unsigned long)ms + 50, 100), whole = car_udiv(tenths, 10);
    char d[16]; unsigned k = 0;
    d[k++] = (char)('0' + (tenths - whole * 10)); d[k++] = '.';
    do { unsigned long q = car_udiv(whole, 10); d[k++] = (char)('0' + (whole - q * 10)); whole = q; } while (whole && k < sizeof d);
    while (k && n + 1 < cap) b[n++] = d[--k];
    return lt_put(b, n, cap, " s");
}

/* The line, terminated; its length. */
static inline unsigned lt_text(const struct LaunchTimer* t, char* b, unsigned cap) {
    unsigned n = 0;
    if (!cap) return 0;
    n = lt_put(b, n, cap, "0-60 mph  ");
    if (t->state == LT_RUN) n = lt_put(b, n, cap, "timing...");
    else if (t->state == LT_READY) n = lt_put(b, n, cap, "ready");
    else if (t->last >= 0) n = lt_put_secs(b, n, cap, t->last);
    else n = lt_put(b, n, cap, "--");
    if (t->state != LT_RUN && t->best >= 0) {
        n = lt_put(b, n, cap, "  (best ");
        n = lt_put_secs(b, n, cap, t->best);
        n = lt_put(b, n, cap, ")");
    }
    b[n] = 0;
    return n;
}
#endif
