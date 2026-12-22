#ifndef CPL_GFORCE_CIRCLE_H
#define CPL_GFORCE_CIRCLE_H
/* The Performance page's g-force circle: the pictures of the circle and of its dot (png_out.h), and where the dot is.
 * The outer ring is 0.5 g, as the bars' ends are, the inner one 0.25 g. The dot is right of the middle when the sideways
 * bar is (a left turn), above it speeding up and below it braking; beyond the ring it stays on it.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (car_udiv).
 * Host tests: bmw-cic-mmi-notes/tests/gforce_views_test.c. */
#include "gforce.h"
#include "png_out.h"

/* Pixels: the circle's picture, its ring, the dot's picture and the dot; where the page has the circle (CPPlugin.xml).
 * GC_PNG_CAP: room for either picture. */
enum { GC_SIZE = 320, GC_R = 146, GC_DOT = 26, GC_DOT_R = 11, GC_X = 10, GC_Y = 66, GC_PNG_CAP = 65536 };

struct GcDot { int x, y; };        /* from the middle: right, down */

static inline void gc_dot(struct GcDot* d, int lat, int lon) {
    int x = (int)car_rdiv((long)lat * GC_R, GF_FULL_UNITS), y = -(int)car_rdiv((long)lon * GC_R, GF_FULL_UNITS);
    if (x * x + y * y > GC_R * GC_R) {                     /* the longest part of the way, in 1/65536, still on the ring */
        int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, part = 0;
        for (int step = 32768; step; step >>= 1) {
            int px = ax * (part + step) >> 16, py = ay * (part + step) >> 16;
            if (px * px + py * py <= GC_R * GC_R) part += step;
        }
        ax = ax * part >> 16; ay = ay * part >> 16;
        x = x < 0 ? -ax : ax; y = y < 0 ? -ay : ay;
    }
    d->x = x; d->y = y;
}

/* 0..255: how much of a pixel is inside a disc of radius r half pixels; d2: the pixel's distance from the middle,
 * squared, in half pixels; per: 65280 / (4 * r) (gc_per). */
static inline unsigned gc_per(int r) { return (unsigned)car_udiv(65280UL, (unsigned long)r * 4UL); }
static inline int gc_inside(int d2, int r, unsigned per) {
    int in = (r + 1) * (r + 1) - d2;
    if (in <= 0) return 0;
    if (in >= 4 * r) return 255;
    return (int)((unsigned)in * per >> 8);
}
/* p towards the colour c (red, green, blue, opacity), a of 255 of the way. */
static inline void gc_mix(unsigned char* p, const unsigned char* c, int a) {
    if (a <= 0) return;
    if (!p[3]) { p[0] = c[0]; p[1] = c[1]; p[2] = c[2]; }  /* nothing there yet: no dark edge */
    a += a >> 7;                                           /* 0..256 */
    for (int i = 0; i < 4; ++i) p[i] = (unsigned char)(p[i] + ((c[i] - p[i]) * a >> 8));
}
static const unsigned char kGcBack[4] = {0, 0, 0, 110}, kGcLine[4] = {150, 150, 150, 170}, kGcRing[4] = {225, 225, 225, 255},
                           kGcDot[4] = {255, 140, 0, 255};

/* PngRowFn. The dot's picture (GC_DOT square); ctx is not used. */
static inline void gc_dot_row(const void* ctx, int y, unsigned char* rgba) {
    int yy = 2 * y + 1 - GC_DOT;
    unsigned per = gc_per(2 * GC_DOT_R);
    (void)ctx;
    for (int i = 0; i < GC_DOT; ++i) {
        unsigned char* p = rgba + 4 * i;
        int xx = 2 * i + 1 - GC_DOT;
        p[0] = p[1] = p[2] = p[3] = 0;
        gc_mix(p, kGcDot, gc_inside(xx * xx + yy * yy, 2 * GC_DOT_R, per));
    }
}
/* PngRowFn. The circle (GC_SIZE square), without a dot; ctx is not used. */
static inline void gc_circle_row(const void* ctx, int y, unsigned char* rgba) {
    static const int kR[2] = {2 * GC_R, GC_R};             /* 0.5 g and 0.25 g, in half pixels */
    int yy = 2 * y + 1 - GC_SIZE, on_line = yy == 1 || yy == -1;
    unsigned per[2][2];
    (void)ctx;
    for (int k = 0; k < 2; ++k) { per[k][0] = gc_per(kR[k] + 2); per[k][1] = gc_per(kR[k] - 2); }
    for (int i = 0; i < GC_SIZE; ++i) {
        unsigned char* p = rgba + 4 * i;
        int xx = 2 * i + 1 - GC_SIZE, d2 = xx * xx + yy * yy;
        p[0] = p[1] = p[2] = p[3] = 0;
        if (d2 >= (kR[0] + 3) * (kR[0] + 3)) continue;
        gc_mix(p, kGcBack, gc_inside(d2, kR[0], per[0][1]));
        if ((on_line || xx == 1 || xx == -1) && d2 < kR[0] * kR[0]) gc_mix(p, kGcLine, 255);
        for (int k = 1; k >= 0; --k)                       /* a ring two pixels wide */
            gc_mix(p, k ? kGcLine : kGcRing, gc_inside(d2, kR[k] + 2, per[k][0]) - gc_inside(d2, kR[k] - 2, per[k][1]));
    }
}

#endif
