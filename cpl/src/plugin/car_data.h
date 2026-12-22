#ifndef CPL_CAR_DATA_H
#define CPL_CAR_DATA_H
/* The Performance page's readings from the car: decoding a signal's field, and picking each reading's source. No HmiMain
 * calls in here (the sources are car_sigs_1121a.h, the reading is cpl_hmi.cpp's, the lines performance.h's).
 *
 * Values (CarValues.v), as the car gives them: speed 0.1 km/h; gear 1..12, CAR_GEAR_P / _R / _N; CAR_U_DIST, the unit
 * it shows distances in: 0 km, 1 miles (none from the car: km).
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no 64-bit arithmetic, no "/" or "%" (SH4 libgcc
 * sfuncs bind to HmiMain's PLT): car_udiv. */

enum CarReading { CAR_SPEED, CAR_GEAR, CAR_U_DIST, CAR_ALL };
enum { CAR_GEAR_P = 100, CAR_GEAR_R = 101, CAR_GEAR_N = 102 };

/* One field of a signal: `size` bytes little-endian at sig + off (signed if sgn). Raw (unsigned) >= none: no value (0: no
 * such floor). With a map: map[raw], -1 or raw >= map_n = no value; otherwise raw * mul / div + add (truncated). */
struct CarField {
    unsigned short off; unsigned char size, sgn;
    long mul, div, add;
    unsigned long none;
    const signed char* map; unsigned char map_n;
};
struct CarValues { unsigned char have[CAR_ALL]; long v[CAR_ALL]; };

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

/* ---- making a line ---- */
#define CAR_SEP " \xC2\xB7 "
struct CarOut { char* p; unsigned n, cap; };
static inline void car_put(struct CarOut* o, const char* s) {
    while (*s) { if (o->n + 1 < o->cap) o->p[o->n++] = *s; ++s; }
}
static inline void car_num(struct CarOut* o, unsigned long u) {
    char t[12], d[2] = {0, 0}; int n = 0;
    do { unsigned long q = car_udiv(u, 10); t[n++] = (char)('0' + (u - q * 10)); u = q; } while (u);
    while (n) { d[0] = t[--n]; car_put(o, d); }
}
static inline void car_none(struct CarOut* o) { car_put(o, "--"); }
static inline int car_miles(const struct CarValues* v) { return v->have[CAR_U_DIST] && v->v[CAR_U_DIST] == 1; }
#endif
