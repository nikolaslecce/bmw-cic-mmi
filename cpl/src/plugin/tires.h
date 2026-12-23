#ifndef CPL_TIRES_H
#define CPL_TIRES_H
/* The Performance page's tire pressures (cpl_hmi.cpp's tires_tick): what Vehicle.CRDCValues gave in each drive, kept in
 * tires.txt, and the chart made of it: three bars a tire (about a week ago, the last drive, now) and an empty slot. A tire
 * losing air steps down while the others stand.
 *
 * The signal has a byte for each wheel, 255 for none; the car sends none until it has been driven for a few minutes, and
 * none again once it has stood. Taken, not proven: 0.025 bar (0.3626 psi) a unit, in the order front left, front right,
 * rear left, rear right.
 *
 * BMW's chart (HmiMain's CPeerL6Chart): its bar is a picture 32 pixels wide, made for 16 bars in its 560 pixels (more lie
 * over each other); a bar's height is value / (yAxisMax - yAxisMin), right only for an axis from 0; a value above the
 * axis draws nothing.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (car_udiv).
 * Host tests: bmw-cic-mmi-notes/tests/tires_test.c. */
#include "gforce.h"

/* TR_N, TR_TOP: the axes' ends in CPPlugin.xml. TR_STOP_MIN: a stop up to this long is the same drive. TR_WEEK_*: how many
 * days old "a week ago" may be. TR_KEEP drives are kept; TR_FILE holds them as text. */
enum { TR_WHEELS = 4, TR_N = 16, TR_TOP = 50, TR_NONE = 999, TR_RAW_NONE = 255, TR_KEEP = 16, TR_STOP_MIN = 60,
       TR_BACK_MIN = 90, TR_WEEK_FROM = 5, TR_WEEK_TO = 21, TR_YEAR_FROM = 2024, TR_FILE = 480 };

/* A drive: its last values and when they came (tr_day, minutes since midnight). */
struct TireDrive { unsigned short day, min; unsigned char raw[TR_WHEELS]; };
/* All 0 is a good start. r: the oldest first, days never going back. */
struct Tires {
    struct TireDrive r[TR_KEEP]; int n;
    int live, open;                    /* there are values now (in now); r[n - 1] is this drive */
    unsigned char now[TR_WHEELS];
    unsigned today;                    /* 0: no clock yet */
    int dirty;                         /* tires.txt is behind: the caller clears it */
};

/* The day's number, 1 for January 1, 2024; 0 for a date that cannot be (the CIC's clock before it is set). */
static inline unsigned tr_day(unsigned y, unsigned m, unsigned d) {
    static const unsigned char len[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    unsigned n = 0, i;
    if (y < TR_YEAR_FROM || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    for (i = TR_YEAR_FROM; i < y; ++i) n += i & 3 ? 365 : 366;
    for (i = 1; i < m; ++i) n += len[i - 1] + (i == 2 && !(y & 3) ? 1u : 0u);
    return n + d;
}
static inline unsigned tr_psi(unsigned raw) { return (unsigned)car_udiv((unsigned long)raw * 3626UL + 5000UL, 10000UL); }

static inline void tr_drop(struct Tires* t, int i) {
    for (--t->n; i < t->n; ++i) t->r[i] = t->r[i + 1];
}
/* This drive's record: the one there is, or a new one. Of a day gone by only the last drive is kept, so that weeks fit. */
static inline struct TireDrive* tr_drive(struct Tires* t, unsigned day, unsigned min) {
    while (t->n && t->r[t->n - 1].day > day + 1) { tr_drop(t, t->n - 1); t->open = 0; }   /* the clock was wrong once */
    if (t->n) {
        struct TireDrive* last = &t->r[t->n - 1];
        long gap = ((long)day - (long)last->day) * 1440L + (long)min - (long)last->min;
        if (gap >= -(long)TR_BACK_MIN && gap <= TR_STOP_MIN) { t->open = 1; return last; }
        if (last->day > day) return 0;                                  /* tomorrow's: the clock is being set */
        if (t->n >= 2 && t->r[t->n - 2].day == last->day) tr_drop(t, t->n - 2);
        else if (t->n == TR_KEEP) tr_drop(t, 0);
    }
    struct TireDrive* r = &t->r[t->n++];
    r->day = (unsigned short)day; r->min = (unsigned short)min;
    for (int w = 0; w < TR_WHEELS; ++w) r->raw[w] = TR_RAW_NONE;
    t->open = 1;
    return r;
}
static inline unsigned tr_cell(const struct Tires* t, int i);
/* The signal's four bytes and the car's clock (day 0: none, then nothing is kept). 1: the chart or its texts changed. */
static inline int tr_feed(struct Tires* t, const unsigned char* raw, unsigned day, unsigned min) {
    unsigned short was[TR_N];
    int i, live = 0, changed = 0;
    for (i = 0; i < TR_N; ++i) was[i] = (unsigned short)tr_cell(t, i);
    for (i = 0; i < TR_WHEELS; ++i) {
        if (raw[i] != TR_RAW_NONE) live = 1;
        if (t->now[i] != raw[i]) { t->now[i] = raw[i]; changed = 1; }
    }
    if (live != t->live) changed = 1;
    else if (!live) changed = 0;                                        /* now[] has no meaning then */
    if (day) t->today = day;
    t->live = live;
    if (!live) t->open = 0;
    else if (day) {
        struct TireDrive* r = tr_drive(t, day, min);
        if (r) {
            if (r->day != day || r->min != min) { r->day = (unsigned short)day; r->min = (unsigned short)min; t->dirty = 1; }
            for (i = 0; i < TR_WHEELS; ++i)
                if (raw[i] != TR_RAW_NONE && r->raw[i] != raw[i]) { r->raw[i] = raw[i]; t->dirty = 1; }
        }
    }
    for (i = 0; i < TR_N; ++i) if (was[i] != tr_cell(t, i)) changed = 1;
    return changed;
}

/* The last drive before this one, -1 none. */
static inline int tr_last(const struct Tires* t) { return t->n - (t->open ? 2 : 1); }
/* The newest drive before that, 5 to 21 days old; -1 none. */
static inline int tr_week(const struct Tires* t) {
    int i = tr_last(t);
    if (i < 0) return -1;
    unsigned today = t->today ? t->today : t->r[t->n - 1].day;
    for (--i; i >= 0; --i)
        if (today >= t->r[i].day + (unsigned)TR_WEEK_FROM) return today <= t->r[i].day + (unsigned)TR_WEEK_TO ? i : -1;
    return -1;
}
/* The chart's row i (0..TR_N - 1). */
static inline unsigned tr_cell(const struct Tires* t, int i) {
    int w = i >> 2, bar = i & 3, k = bar == 0 ? tr_week(t) : tr_last(t);
    unsigned raw = TR_RAW_NONE, psi;
    if (bar == 2) { if (t->live) raw = t->now[w]; }
    else if (bar < 2 && k >= 0) raw = t->r[k].raw[w];
    if (raw == TR_RAW_NONE) return TR_NONE;
    psi = tr_psi(raw);
    return psi > TR_TOP ? TR_TOP : psi;
}
static inline unsigned tr_num(char* b, unsigned n, unsigned cap, unsigned long v) {
    struct CarOut o; o.p = b; o.n = n; o.cap = cap;
    car_num(&o, v);
    return o.n;
}
/* "FL 30": now, or in the last drive while the car sends nothing; "FL --". */
static inline unsigned tr_wheel_text(const struct Tires* t, int w, char* b, unsigned cap) {
    static const char* const name[TR_WHEELS] = {"FL ", "FR ", "RL ", "RR "};
    unsigned n, raw = TR_RAW_NONE;
    if (!cap) return 0;
    if (t->live) raw = t->now[w];
    else if (tr_last(t) >= 0) raw = t->r[tr_last(t)].raw[w];
    n = gf_put(b, 0, cap, name[w]);
    n = raw == TR_RAW_NONE ? gf_put(b, n, cap, "--") : tr_num(b, n, cap, tr_psi(raw));
    b[n] = 0;
    return n;
}
/* What the bars are. */
static inline unsigned tr_line(const struct Tires* t, char* b, unsigned cap) {
    unsigned n;
    if (!cap) return 0;
    if (!t->live) n = gf_put(b, 0, cap, t->n ? "Last drive's values" CAR_SEP "drive to update" : "No values yet" CAR_SEP "drive a few minutes");
    else n = gf_put(b, 0, cap, tr_last(t) >= 0 ? "Bars: week ago" CAR_SEP "last drive" CAR_SEP "now" : "Now" CAR_SEP "past drives fill in later");
    b[n] = 0;
    return n;
}

/* ---- tires.txt: "tires 1", then a line a drive: day, minute, the four bytes ---- */
#define TR_HEAD "tires 1\n"
static inline unsigned tr_save(const struct Tires* t, char* b, unsigned cap) {
    unsigned n;
    if (!cap) return 0;
    n = gf_put(b, 0, cap, TR_HEAD);
    for (int i = 0; i < t->n; ++i) {
        n = tr_num(b, n, cap, t->r[i].day); n = gf_put(b, n, cap, " "); n = tr_num(b, n, cap, t->r[i].min);
        for (int w = 0; w < TR_WHEELS; ++w) { n = gf_put(b, n, cap, " "); n = tr_num(b, n, cap, t->r[i].raw[w]); }
        n = gf_put(b, n, cap, "\n");
    }
    b[n] = 0;
    return n;
}
/* Into an empty t. A line that is not whole, or older than the one before it, is left out. */
static inline void tr_load(struct Tires* t, const char* s, unsigned len) {
    static const char head[] = TR_HEAD;
    unsigned at = 0, k;
    for (k = 0; k + 1 < sizeof head; ++k) if (k >= len || s[k] != head[k]) return;
    for (at = k; at < len;) {
        unsigned v[2 + TR_WHEELS], end = at, ok = 1, i;
        while (end < len && s[end] != '\n') ++end;
        if (end == len) return;
        for (i = 0; i < 2 + TR_WHEELS && ok; ++i) {
            unsigned from = at;
            for (v[i] = 0; at < end && s[at] >= '0' && s[at] <= '9' && at - from < 5; ++at) v[i] = v[i] * 10 + (unsigned)(s[at] - '0');
            ok = at > from && (i == 1 + TR_WHEELS ? at == end : at < end && s[at] == ' ');
            ++at;
        }
        at = end + 1;
        ok = ok && v[0] && v[0] <= 65535 && v[1] < 1440;
        for (i = 0; i < TR_WHEELS && ok; ++i) ok = v[2 + i] <= 255;
        if (!ok || (t->n && v[0] < t->r[t->n - 1].day)) continue;
        if (t->n == TR_KEEP) tr_drop(t, 0);
        struct TireDrive* r = &t->r[t->n++];
        r->day = (unsigned short)v[0]; r->min = (unsigned short)v[1];
        for (i = 0; i < TR_WHEELS; ++i) r->raw[i] = (unsigned char)v[2 + i];
    }
}

#endif
