/* The Performance page's 60-0 mph braking distance: pure logic, fed GPS speed samples (cm/s), no libc (C99 and C++).
 * A run starts at the sample where the speed drops through BT_START_CMS (60 mph: previous >= it, this one under it);
 * from there each sample adds speed x dt (dt capped at BT_DT_CAP_MS) until the speed is under BT_STOP_CMS. A lost fix,
 * the speed back over 60 or BT_MAX_MS abort the run. The shortest distance is kept as the best. The line: empty (the
 * page hides its row) until a run has finished, then the last distance, which stays until the next one.
 * Host tests: bmw-cic-mmi-notes/tests/brake_test_test.c. */
#ifndef BRAKE_TEST_H
#define BRAKE_TEST_H
#include "car_data.h"   /* car_udiv: no libc division in the plugin */

enum { BT_START_CMS = 2682, BT_STOP_CMS = 50, BT_DT_CAP_MS = 2000, BT_MAX_MS = 15000 };

typedef struct BrakeTest {
    int run;
    long start;
    unsigned long dist;   /* cm so far */
    long prev_at;
    int prev_spd;
    int have_prev;
    long last;            /* the last finished run (cm), -1 none */
    long best;            /* -1 none */
    long done;            /* a finished run not yet taken by bt_done, -1 none */
} BrakeTest;

static inline void bt_reset(BrakeTest* b) {
    b->run = 0; b->start = 0; b->dist = 0; b->prev_at = 0; b->prev_spd = 0; b->have_prev = 0;
    b->last = -1; b->best = -1; b->done = -1;
}

static inline void bt_feed(BrakeTest* b, long now, int spd, int valid) {
    if (!valid) { b->run = 0; b->have_prev = 0; return; }
    if (spd < 0) spd = 0;
    if (b->run) {
        if (spd >= BT_START_CMS || now - b->start > BT_MAX_MS) b->run = 0;
        else {
            if (now > b->prev_at) {
                unsigned long dt = (unsigned long)(now - b->prev_at);
                if (dt > BT_DT_CAP_MS) dt = BT_DT_CAP_MS;
                b->dist += car_udiv((unsigned long)spd * dt + 500, 1000);
            }
            if (spd < BT_STOP_CMS) {
                long d = (long)b->dist;
                b->last = d; b->done = d;
                if (b->best < 0 || d < b->best) b->best = d;
                b->run = 0;
            }
        }
    } else if (b->have_prev && b->prev_spd >= BT_START_CMS && spd < BT_START_CMS) {
        b->run = 1; b->start = now; b->dist = 0;
    }
    b->prev_at = now; b->prev_spd = spd; b->have_prev = 1;
}

/* A run finished since the last call: its distance (cm), once; -1 otherwise. */
static inline long bt_done(BrakeTest* b) {
    long d = b->done;
    b->done = -1;
    return d;
}

static inline unsigned bt_put(char* b, unsigned n, unsigned cap, const char* s) {
    while (*s && n + 1 < cap) b[n++] = *s++;
    return n;
}
static inline unsigned bt_put_uint(char* b, unsigned n, unsigned cap, unsigned long v) {
    char d[16]; unsigned k = 0;
    do { unsigned long q = car_udiv(v, 10); d[k++] = (char)('0' + (v - q * 10)); v = q; } while (v && k < sizeof d);
    while (k && n + 1 < cap) b[n++] = d[--k];
    return n;
}
/* cm as whole meters, rounded. */
static inline unsigned long bt_m(long cm) { return car_udiv((unsigned long)cm + 50, 100); }

static inline unsigned bt_put_dist(char* b, unsigned n, unsigned cap, int metric, long cm) {
    n = bt_put_uint(b, n, cap, metric ? bt_m(cm) : car_udiv((unsigned long)cm * 3281 + 50000, 100000));
    return bt_put(b, n, cap, metric ? " m" : " ft");
}

/* "60-0 mph  125 ft · best 121 ft" (meters when metric), empty before the first finished run; terminated; its length. */
static inline unsigned bt_text(const BrakeTest* t, int metric, char* b, unsigned cap) {
    unsigned n = 0;
    if (!cap) return 0;
    if (t->last >= 0) {
        n = bt_put_dist(b, bt_put(b, n, cap, "60-0 mph  "), cap, metric, t->last);
        n = bt_put_dist(b, bt_put(b, n, cap, CAR_SEP "best "), cap, metric, t->best);
    }
    b[n] = 0;
    return n;
}
#endif
