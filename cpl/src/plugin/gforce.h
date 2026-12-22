#ifndef CPL_GFORCE_H
#define CPL_GFORCE_H
/* The Performance page's g-force bars (cpl_hmi.cpp's trac_tick) and the wheel speed in cm/s. No HmiMain calls in here.
 *
 * Decoded from the 2026-12-20 drive (plugin.log "traction:" lines): CAccelerationVehicle holds two 12-bit signed values,
 * longitudinal at +126 (positive speeding up, negative braking: it follows the change of the wheel speed) and, at +128,
 * the one that follows the steering (taken as lateral, positive in a left turn: the right wheels turn faster then).
 * One unit is about 0.025 m/s2 (fit 0.0234). CWheelSpeed's raw unit is 1/16 km/h (1.736 cm/s: GPS at steady speed
 * gave 1.741).
 *
 * A bar is 50 at 0 g and 0 or 100 at GF_FULL_UNITS (0.5 g) or more, on the side the force pushes you: sideways, right
 * when the car turns left; brake / accel, right (the + end) speeding up and left (the - end) braking.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (car_udiv). */
#include "car_data.h"

enum { GF_FULL_UNITS = 196, GF_DIR_MIN_CG = 2 };   /* 0.5 g = 0.5 * 9.80665 / 0.025; directions from 0.02 g */
enum { GF_SIDE = 0, GF_LONG = 1 };

/* The 12-bit signed value in lo and the low nibble of hi. */
static inline int gf_s12(unsigned char lo, unsigned char hi) {
    int v = lo | (int)(hi & 0x0f) << 8;
    return v >= 2048 ? v - 4096 : v;
}
static inline int gf_bar(int units) {
    unsigned a = (unsigned)(units < 0 ? -units : units);
    if (a > GF_FULL_UNITS) a = GF_FULL_UNITS;
    int d = (int)car_udiv((unsigned long)a * 50UL + GF_FULL_UNITS / 2, GF_FULL_UNITS);
    return units < 0 ? 50 - d : 50 + d;
}
/* |units| in hundredths of g, rounded (0.025 / 9.80665 = 0.002549). */
static inline unsigned gf_cg(int units) {
    unsigned long a = (unsigned long)(units < 0 ? -units : units);
    return (unsigned)car_udiv(a * 2549UL + 5000UL, 10000UL);
}
static inline unsigned gf_put(char* b, unsigned n, unsigned cap, const char* s) {
    while (*s && n + 1 < cap) b[n++] = *s++;
    return n;
}
/* "0.25 g" */
static inline unsigned gf_put_g(char* b, unsigned n, unsigned cap, int units) {
    char d[8];
    unsigned cg = gf_cg(units), whole = (unsigned)car_udiv(cg, 100), frac = cg - whole * 100;
    unsigned k = 0, t = (unsigned)car_udiv(frac, 10);
    if (whole >= 10) { unsigned w10 = (unsigned)car_udiv(whole, 10); d[k++] = (char)('0' + w10); whole -= w10 * 10; }
    d[k++] = (char)('0' + whole); d[k++] = '.'; d[k++] = (char)('0' + t); d[k++] = (char)('0' + frac - t * 10);
    d[k] = 0;
    return gf_put(b, gf_put(b, n, cap, d), cap, " g");
}
/* "Sideways 0.12 g, right", "Braking 0.25 g", ... ("--" without a signal); always 0-terminated. */
static inline unsigned gf_text(char* b, unsigned cap, int kind, int units, int have) {
    unsigned n = 0;
    if (!cap) return 0;
    unsigned cg = gf_cg(units);
    int dir = have && cg >= GF_DIR_MIN_CG;
    if (kind == GF_LONG) n = gf_put(b, n, cap, !dir ? "Brake / accel " : units > 0 ? "Accelerating " : "Braking ");
    else n = gf_put(b, n, cap, "Sideways ");
    if (!have) n = gf_put(b, n, cap, "--");
    else {
        n = gf_put_g(b, n, cap, units);
        if (kind == GF_SIDE && dir) n = gf_put(b, n, cap, units > 0 ? ", right" : ", left");
    }
    b[n] = 0;
    return n;
}
/* CWheelSpeed raw (1/16 km/h) in cm/s, rounded; the mean of the four wheels. */
static inline unsigned long ws_cms(unsigned raw) { return car_udiv((unsigned long)raw * 17361UL + 5000UL, 10000UL); }
static inline unsigned ws_avg4(unsigned a, unsigned b, unsigned c, unsigned d) {
    return (unsigned)car_udiv((unsigned long)a + b + c + d + 2UL, 4UL);
}

#endif
