#ifndef CPL_CAR_DATA_H
#define CPL_CAR_DATA_H
/* The "Car data" page's readings: decoding a signal's field, and the page's six lines in the iDrive's units. No HmiMain
 * calls in here (the sources are car_sigs_1121a.h, the reading is cpl_hmi.cpp's).
 *
 * Values (CarValues.v), as the car gives them:
 *   temperatures 0.1 °C; fuel 0.1 L; range and mileage km; speed 0.1 km/h; rpm rpm
 *   averages     0.1 of the unit the car shows them in, which comes with them (CAR_U_CONS, CAR_U_SPEED): BMW's own
 *                code passes them on as they are, and so does this page
 *   gear         1..12 = D1..D12, CAR_GEAR_P / _R / _N
 *   units        CAR_U_TEMP 0 °C 1 °F; CAR_U_DIST 0 km 1 mi; CAR_U_VOL CAR_VOL_*; CAR_U_CONS CAR_CONS_*;
 *                CAR_U_SPEED 0 km/h 1 mph. A unit the car hasn't given: metric; an average without its unit: "--".
 * Whole numbers are rounded half away from zero. A missing value is "--", without its unit.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no 64-bit arithmetic, no "/" or "%" (SH4 libgcc
 * sfuncs bind to HmiMain's PLT): car_udiv. */

enum CarReading {
    CAR_ENGINE_TEMP, CAR_OIL_TEMP, CAR_OUTSIDE_TEMP, CAR_FUEL, CAR_RANGE, CAR_AVG_CONS, CAR_AVG_SPEED, CAR_RPM, CAR_SPEED,
    CAR_GEAR, CAR_MILEAGE, CAR_N,
    CAR_U_TEMP = CAR_N, CAR_U_DIST, CAR_U_VOL, CAR_U_CONS, CAR_U_SPEED, CAR_ALL
};
enum { CAR_GEAR_P = 100, CAR_GEAR_R = 101, CAR_GEAR_N = 102 };
enum { CAR_VOL_L = 0, CAR_VOL_US_GAL = 1, CAR_VOL_UK_GAL = 2 };
enum { CAR_CONS_L100 = 0, CAR_CONS_MPG_US = 1, CAR_CONS_MPG_UK = 2, CAR_CONS_KM_L = 3 };

/* One field of a signal: `size` bytes little-endian at sig + off (signed if sgn). Raw (unsigned) >= none: no value (0: no
 * such floor). With a map: map[raw], -1 or raw >= map_n = no value; otherwise raw * mul / div + add (truncated). */
struct CarField {
    unsigned short off; unsigned char size, sgn;
    long mul, div, add;
    unsigned long none;
    const signed char* map; unsigned char map_n;
};
struct CarValues { unsigned char have[CAR_ALL]; long v[CAR_ALL]; };
/* The words, translated by the caller; dec: the decimal mark. */
struct CarWords { const char *engine, *oil, *outside, *fuel, *range, *average, *gear, *mileage; char dec; };
enum { CAR_LINES = 6 };

/* a / b, 0 when b is 0. */
static inline unsigned long car_udiv(unsigned long a, unsigned long b) {
    if (!b) return 0;
    unsigned long q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((a >> i) & 1);
        if (r >= b) { r -= b; q |= 1UL << i; }
    }
    return q;
}
/* a / b rounded half away from zero. */
static inline long car_rdiv(long a, unsigned long b) {
    return a >= 0 ? (long)car_udiv((unsigned long)a + (b >> 1), b) : -(long)car_udiv((unsigned long)-a + (b >> 1), b);
}
/* a * n / d rounded, for d * (n + 1) < 2^32: a = q * d + r. */
static inline long car_scale(long a, unsigned long n, unsigned long d) {
    unsigned long u = a < 0 ? (unsigned long)-a : (unsigned long)a, q = car_udiv(u, d), r = u - q * d;
    long x = (long)(q * n + car_udiv(r * n + (d >> 1), d));
    return a < 0 ? -x : x;
}

static inline int car_decode(const unsigned char* sig, const struct CarField* f, long* out) {
    const unsigned char* p = sig + f->off;
    unsigned long raw;
    if (f->size == 1) raw = p[0];
    else if (f->size == 2) raw = p[0] | (unsigned long)p[1] << 8;
    else if (f->size == 4) raw = p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24;
    else return 0;
    if (f->none && raw >= f->none) return 0;
    if (f->map) {
        if (raw >= f->map_n || f->map[raw] < 0) return 0;
        *out = f->map[raw];
        return 1;
    }
    long x = (long)raw;
    if (f->sgn && f->size == 1) x = (long)(signed char)raw;
    if (f->sgn && f->size == 2) x = (long)(short)raw;
    x *= f->mul;
    if (f->div != 1) x = x >= 0 ? (long)car_udiv((unsigned long)x, (unsigned long)f->div) : -(long)car_udiv((unsigned long)-x, (unsigned long)f->div);
    *out = x + f->add;
    return 1;
}
/* A reading's source: field f of signal sig, taken only if the guard field `when` decodes (when.size 0: no guard). */
struct CarSrc { unsigned char reading; unsigned char sig; struct CarField f; struct CarField when; };
/* Each reading from the first of src[0..n) whose signal has a value (sig[s] not 0) and whose guard and field decode;
 * from[reading] (if from is not 0): the index of that source. */
static inline void car_pick(const struct CarSrc* src, unsigned n, const unsigned char* const* sig, struct CarValues* v,
                            unsigned char* from) {
    unsigned k;
    int r;
    for (r = 0; r < CAR_ALL; ++r) { v->have[r] = 0; v->v[r] = 0; }
    for (k = 0; k < n; ++k) {
        const struct CarSrc* c = &src[k];
        const unsigned char* s = sig[c->sig];
        long x;
        if (c->reading >= CAR_ALL || v->have[c->reading] || !s) continue;
        if (c->when.size && !car_decode(s, &c->when, &x)) continue;
        if (!car_decode(s, &c->f, &x)) continue;
        v->have[c->reading] = 1; v->v[c->reading] = x;
        if (from) from[c->reading] = (unsigned char)k;
    }
}

/* ---- the lines ---- */
#define CAR_SEP " \xC2\xB7 "
#define CAR_DEG "\xC2\xB0"
struct CarOut { char* p; unsigned n, cap; };
static inline void car_put(struct CarOut* o, const char* s) {
    while (*s) { if (o->n + 1 < o->cap) o->p[o->n++] = *s; ++s; }
}
static inline void car_putc(struct CarOut* o, char c) { char s[2] = {c, 0}; car_put(o, s); }
/* v, grouped by 3 with a space from 10 000 up. */
static inline void car_num(struct CarOut* o, long v) {
    char t[16]; int n = 0;
    unsigned long u = v < 0 ? (unsigned long)-v : (unsigned long)v;
    int group = u >= 10000;
    do {
        if (group && n && (n & 3) == 3) t[n++] = ' ';
        unsigned long q = car_udiv(u, 10);
        t[n++] = (char)('0' + (u - q * 10));
        u = q;
    } while (u);
    if (v < 0) car_putc(o, '-');
    while (n) car_putc(o, t[--n]);
}
/* v tenths, with one decimal. */
static inline void car_tenths(struct CarOut* o, long v, char dec) {
    if (v < 0) { car_putc(o, '-'); v = -v; }
    long w = (long)car_udiv((unsigned long)v, 10);
    car_num(o, w); car_putc(o, dec); car_putc(o, (char)('0' + (v - w * 10)));
}
static inline int car_unit(const struct CarValues* v, int u) { return v->have[u] ? (int)v->v[u] : 0; }
static inline void car_none(struct CarOut* o) { car_put(o, "--"); }
static inline void car_word(struct CarOut* o, const char* w) { car_put(o, w); car_putc(o, ' '); }
static inline void car_temp(struct CarOut* o, const struct CarValues* v, int r) {
    if (!v->have[r]) { car_none(o); return; }
    int f = car_unit(v, CAR_U_TEMP) == 1;
    car_num(o, f ? car_rdiv(v->v[r] * 9 + 1600, 50) : car_rdiv(v->v[r], 10));
    car_put(o, f ? " " CAR_DEG "F" : " " CAR_DEG "C");
}
static inline void car_dist(struct CarOut* o, const struct CarValues* v, int r) {
    if (!v->have[r]) { car_none(o); return; }
    int mi = car_unit(v, CAR_U_DIST) == 1;
    car_num(o, mi ? car_scale(v->v[r], 15625, 25146) : v->v[r]);        /* 1 mi = 1.609344 km = 25146/15625 */
    car_put(o, mi ? " mi" : " km");
}
static inline void car_speed(struct CarOut* o, const struct CarValues* v) {
    if (!v->have[CAR_SPEED]) { car_none(o); return; }
    int mi = car_unit(v, CAR_U_DIST) == 1;
    car_num(o, mi ? car_scale(v->v[CAR_SPEED], 15625, 251460) : car_rdiv(v->v[CAR_SPEED], 10));
    car_put(o, mi ? " mph" : " km/h");
}
static inline void car_fuel(struct CarOut* o, const struct CarValues* v) {
    if (!v->have[CAR_FUEL]) { car_none(o); return; }
    int u = car_unit(v, CAR_U_VOL);
    long x = v->v[CAR_FUEL];
    if (u == CAR_VOL_US_GAL) { car_num(o, car_scale(x, 425, 16088)); car_put(o, " gal"); }      /* 1 / 37.854 */
    else if (u == CAR_VOL_UK_GAL) { car_num(o, car_scale(x, 2289, 104060)); car_put(o, " gal"); } /* 1 / 45.461 */
    else { car_num(o, car_rdiv(x, 10)); car_put(o, " L"); }
}
static inline void car_avg_cons(struct CarOut* o, const struct CarValues* v, char dec) {
    if (!v->have[CAR_AVG_CONS] || !v->have[CAR_U_CONS]) { car_none(o); return; }
    static const char* const unit[4] = {" L/100 km", " mpg", " mpg", " km/L"};
    long u = v->v[CAR_U_CONS];
    if (u < 0 || u > 3) { car_none(o); return; }
    car_tenths(o, v->v[CAR_AVG_CONS], dec); car_put(o, unit[u]);
}
static inline void car_avg_speed(struct CarOut* o, const struct CarValues* v) {
    if (!v->have[CAR_AVG_SPEED] || !v->have[CAR_U_SPEED]) { car_none(o); return; }
    car_num(o, car_rdiv(v->v[CAR_AVG_SPEED], 10)); car_put(o, v->v[CAR_U_SPEED] == 1 ? " mph" : " km/h");
}
static inline void car_gear(struct CarOut* o, const struct CarValues* v) {
    if (!v->have[CAR_GEAR]) { car_none(o); return; }
    long g = v->v[CAR_GEAR];
    if (g == CAR_GEAR_P) car_put(o, "P");
    else if (g == CAR_GEAR_R) car_put(o, "R");
    else if (g == CAR_GEAR_N) car_put(o, "N");
    else if (g >= 1 && g <= 12) { car_putc(o, 'D'); car_num(o, g); }
    else car_none(o);
}

/* Line 0..CAR_LINES-1 into out (NUL-terminated, never past cap); its length. */
static inline unsigned car_line(char* out, unsigned cap, int line, const struct CarValues* v, const struct CarWords* w) {
    struct CarOut o = {out, 0, cap};
    if (!cap) return 0;
    switch (line) {
    case 0: car_word(&o, w->engine); car_temp(&o, v, CAR_ENGINE_TEMP); car_put(&o, CAR_SEP);
            car_word(&o, w->oil); car_temp(&o, v, CAR_OIL_TEMP); break;
    case 1: car_word(&o, w->outside); car_temp(&o, v, CAR_OUTSIDE_TEMP); break;
    case 2: car_word(&o, w->fuel); car_fuel(&o, v); car_put(&o, CAR_SEP); car_word(&o, w->range); car_dist(&o, v, CAR_RANGE); break;
    case 3: car_word(&o, w->average); car_avg_cons(&o, v, w->dec); car_put(&o, CAR_SEP); car_avg_speed(&o, v); break;
    case 4: if (v->have[CAR_RPM]) { car_num(&o, v->v[CAR_RPM]); car_put(&o, " rpm"); } else car_none(&o);
            car_put(&o, CAR_SEP); car_speed(&o, v); car_put(&o, CAR_SEP); car_word(&o, w->gear); car_gear(&o, v); break;
    case 5: car_word(&o, w->mileage); car_dist(&o, v, CAR_MILEAGE); break;
    default: break;
    }
    out[o.n] = 0;
    return o.n;
}
#endif
