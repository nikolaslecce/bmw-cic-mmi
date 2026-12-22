/* The Car data page's quarter-mile timer: pure logic, fed GPS speed samples (cm/s), no libc (C99 and C++).
 * Armed ("ready") after a full second stopped (under QM_MOVE_CMS with a valid fix), like the 0-60 timer; a run starts
 * at the last stopped sample once the speed rises past QM_MOVE_CMS. Distance is the speed integrated over time
 * (trapezoids, a gap capped at QM_GAP_MS); the run ends where it reaches QM_DIST_CM (402.34 m), interpolated within
 * the last sample gap, with the speed of that sample as the trap speed. A lost fix, falling back under QM_MOVE_CMS
 * or QM_MAX_MS without finishing abort the run. The lowest time is kept as the best.
 * Host tests: bmw-cic-mmi-notes/tests/quarter_mile_test.c. */
#ifndef QUARTER_MILE_H
#define QUARTER_MILE_H
#include "launch_timer.h"   /* lt_put, lt_put_secs; car_udiv: no libc division in the plugin */

enum { QM_MOVE_CMS = 50, QM_ARM_MS = 1000, QM_MAX_MS = 60000, QM_GAP_MS = 2000 };
enum { QM_DIST_CM = 40234 };
enum { QM_IDLE = 0, QM_READY = 1, QM_RUN = 2 };

struct QuarterMile {
    int state;
    int still;          /* stopped samples are running from still_at */
    long still_at;
    long start;         /* the run: its start, the previous sample */
    unsigned long dist; /* cm covered in the run */
    long prev_at;
    int prev_spd;
    int have_prev;
    long last;          /* the last finished run (ms), -1 none */
    int last_mph;       /* its trap speed */
    long best;          /* -1 none */
    long done;          /* a finished run not yet taken by qm_done, -1 none */
};

static inline void qm_reset(struct QuarterMile* q) {
    q->state = QM_IDLE; q->still = 0; q->still_at = 0; q->start = 0; q->dist = 0;
    q->prev_at = 0; q->prev_spd = 0; q->have_prev = 0;
    q->last = -1; q->last_mph = 0; q->best = -1; q->done = -1;
}

/* cm/s -> mph, rounded (1 cm/s = 0.02237 mph). */
static inline int qm_mph(int cms) {
    if (cms <= 0) return 0;
    return (int)car_udiv((unsigned long)cms * 2237UL + 50000UL, 100000UL);
}

static inline void qm_feed(struct QuarterMile* q, long now, int spd, int valid) {
    if (!valid) { q->state = QM_IDLE; q->still = 0; q->have_prev = 0; return; }
    if (spd < 0) spd = 0;
    if (q->state == QM_READY && spd >= QM_MOVE_CMS) {
        q->state = QM_RUN; q->dist = 0;
        q->start = q->have_prev ? q->prev_at : now;
    }
    if (q->state == QM_RUN) {
        if (spd < QM_MOVE_CMS || now - q->start > QM_MAX_MS) q->state = QM_IDLE;
        else if (q->have_prev && now > q->prev_at) {
            unsigned long dt = (unsigned long)(now - q->prev_at);
            if (dt > QM_GAP_MS) dt = QM_GAP_MS;
            unsigned long seg = car_udiv((unsigned long)(q->prev_spd + spd) * dt + 1000UL, 2000UL);
            if (q->dist + seg >= (unsigned long)QM_DIST_CM) {
                long cross = now;
                if (seg) cross = q->prev_at + (long)car_udiv(dt * ((unsigned long)QM_DIST_CM - q->dist) + (seg >> 1), seg);
                long ms = cross - q->start;
                if (ms < 0) ms = 0;
                q->last = ms; q->done = ms; q->last_mph = qm_mph(spd);
                if (q->best < 0 || ms < q->best) q->best = ms;
                q->state = QM_IDLE;
            } else q->dist += seg;
        }
    }
    if (spd < QM_MOVE_CMS) {
        if (!q->still) { q->still = 1; q->still_at = now; }
        if (q->state == QM_IDLE && now - q->still_at >= QM_ARM_MS) q->state = QM_READY;
    } else q->still = 0;
    q->prev_at = now; q->prev_spd = spd; q->have_prev = 1;
}

/* A run finished since the last call: its time (ms), once; -1 otherwise. */
static inline long qm_done(struct QuarterMile* q) {
    long d = q->done;
    q->done = -1;
    return d;
}

static inline unsigned qm_put_uint(char* b, unsigned n, unsigned cap, unsigned long v) {
    char d[12]; unsigned k = 0;
    do { unsigned long t = car_udiv(v, 10); d[k++] = (char)('0' + (v - t * 10)); v = t; } while (v && k < sizeof d);
    while (k && n + 1 < cap) b[n++] = d[--k];
    return n;
}

/* The line, terminated; its length. */
static inline unsigned qm_text(const struct QuarterMile* q, char* b, unsigned cap) {
    unsigned n = 0;
    if (!cap) return 0;
    n = lt_put(b, n, cap, "1/4 mi  ");
    if (q->state == QM_RUN) n = lt_put(b, n, cap, "running...");
    else if (q->state == QM_READY) n = lt_put(b, n, cap, "ready");
    else if (q->last >= 0) {
        n = lt_put_secs(b, n, cap, q->last);
        n = lt_put(b, n, cap, " @ ");
        n = qm_put_uint(b, n, cap, (unsigned long)q->last_mph);
        n = lt_put(b, n, cap, " mph");
    } else n = lt_put(b, n, cap, "--");
    if (q->state != QM_RUN && q->best >= 0) {
        n = lt_put(b, n, cap, "  (best ");
        n = lt_put_secs(b, n, cap, q->best);
        n = lt_put(b, n, cap, ")");
    }
    b[n] = 0;
    return n;
}
#endif
