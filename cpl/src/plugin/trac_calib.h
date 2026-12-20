#ifndef CPL_TRAC_CALIB_H
#define CPL_TRAC_CALIB_H
/* The traction bars' wheel-speed scale, learned from GPS, and an axle's slip. No HmiMain calls in here (the reading is
 * cpl_hmi.cpp's trac_tick).
 *
 * The four raw wheel speeds (CWheelSpeed) have unknown units. While GPS is valid, at >= TC_MIN_CMS and with every wheel
 * turning, each tick gives a sample scale = gps_cms * 4 * 1000 / (sum of the 4 raw speeds), i.e. cm/s per raw x1000;
 * the first sample sets it, later ones move it 1/8 of the way (exponential average). Ready after TC_READY samples.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no 64-bit arithmetic, no "/" or "%" (SH4 libgcc
 * sfuncs bind to HmiMain's PLT): car_udiv. */
#include "car_data.h"

enum { TC_MIN_CMS = 500, TC_READY = 5, TC_SLIP_MIN = 30, TC_COUNT_MAX = 60000 };
struct TracCalib { unsigned long scale; unsigned count; };

static inline void tc_reset(struct TracCalib* c) { c->scale = 0; c->count = 0; }
/* One sample: wheel_sum4 the sum of the 4 raw wheel speeds (the caller checks that every wheel turns; a zero sum is
 * refused here); learns only when gps_valid and gps_cms >= TC_MIN_CMS. */
static inline void tc_feed(struct TracCalib* c, unsigned wheel_sum4, int gps_cms, int gps_valid) {
    if (!gps_valid || gps_cms < TC_MIN_CMS || !wheel_sum4) return;
    unsigned long s = car_udiv((unsigned long)gps_cms * 4000UL, (unsigned long)wheel_sum4);
    if (!s) return;
    c->scale = c->count ? (c->scale * 7UL + s + 4UL) >> 3 : s;
    if (c->count < TC_COUNT_MAX) ++c->count;
}
static inline int tc_ready(const struct TracCalib* c) { return c->count >= TC_READY; }
/* A raw wheel speed in cm/s; 0 until ready. */
static inline unsigned long tc_wheel_cms(const struct TracCalib* c, unsigned raw) {
    if (!tc_ready(c)) return 0;
    return car_udiv((unsigned long)raw * c->scale, 1000UL);
}
/* |a - b| as a whole % of the faster wheel (truncated); 0 while both are under TC_SLIP_MIN. */
static inline unsigned tc_slip_pct(unsigned a, unsigned b) {
    if (a < TC_SLIP_MIN && b < TC_SLIP_MIN) return 0;
    unsigned d = a > b ? a - b : b - a, m = a > b ? a : b;
    return (unsigned)car_udiv((unsigned long)d * 100UL, (unsigned long)m);
}
#endif
