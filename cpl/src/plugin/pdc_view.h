#ifndef CPL_PDC_VIEW_H
#define CPL_PDC_VIEW_H
/* Parking-view test page (spike, switch pdctest.on): BMW's PDC top view (HmiMain peer 4047, CPeerL6PDCTopView, the
 * parking-sensor picture) shown on a plugin page. Plugin pages can only ask for the widgets HmiGen's rule file names;
 * the view is not one of them. It is a gauge widget, as the "BigNumber" gauge's widget (4046, CPeerL6FreeEditLabel)
 * is: for one creation, right after the page's button is pressed, the edit label's factory makes a PDC top view
 * instead (cpl_hmi.cpp: pdcv_create). The view then takes HmiMain's own PDC properties: 78..83 front sensors, 84..89
 * rear (CPDCController::onPDCDistanceFront/Rear, one byte each), 91, 92 (two bits), 93, 95 (onPDCStatusFunction,
 * onReverseGear); its window is made taller than the 58-pixel row (getRect / setRect of its IPeerWindow).
 * Addresses and code: HmiMain B1107-501-1121A only (pdcv_guard). No HmiMain calls in here.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (car_udiv). */
#include "gforce.h"

#define PDCV_FVT_SYM "_ZTVN20CPeerL6FreeEditLabel27CPeerL6FreeEditLabelFactoryE"
#define PDCV_PDC_VT_SYM "_ZTV17CPeerL6PDCTopView"
#define PDCV_FVT 0x091ea9e8UL               /* the edit label factory's vtable */
#define PDCV_SLOT_ADDR(fvt) ((fvt) + 16UL)  /* its create(): vtable word 4 (vptr[2]) */
#define PDCV_FREEEDIT_CREATE 0x08a20714UL   /* new CPeerL6FreeEditLabel, returns it + 8 */
#define PDCV_PDC_CREATE 0x08a52d38UL        /* new CPeerL6PDCTopView, returns it + 4 (its IPeerWindow) */
#define PDCV_PDC_VT 0x091efd30UL
#define PDCV_PDC_SET 0x08a53ae0UL           /* the view's property setter (view, id, value) */
#define PDCV_WIN_GET 0x08ac3eb0UL           /* CPeerWindow getRect(window, int[4]) */
#define PDCV_WIN_SET 0x08ac3ed0UL           /* CPeerWindow setRect(window, const int[4], bool) */
enum { PDCV_VT_SET = 84, PDCV_VT_WIN_GET = 188, PDCV_VT_WIN_SET = 192,   /* byte offsets in the view's vtable */
       PDCV_PDC_VPTR_OFF = 8, PDCV_WIN_OFF = 4 };
static const unsigned long kPdcvCode[5][4] = {
    {0x2fc62f86UL, 0x4f222fe6UL, 0xdc0bc70bUL, 0x94113c0cUL},   /* PDCV_FREEEDIT_CREATE */
    {0x2fc62f86UL, 0x4f222fe6UL, 0xdc0bc70bUL, 0x94113c0cUL},   /* PDCV_PDC_CREATE */
    {0x2f962f86UL, 0x2fe62fc6UL, 0xc7894f22UL, 0x3c0cdc88UL},   /* PDCV_PDC_SET */
    {0x4f222fe6UL, 0x74506ef3UL, 0x52416142UL, 0x15212512UL},   /* PDCV_WIN_GET */
    {0x2f962f86UL, 0x2fe62fc6UL, 0xc7184f22UL, 0x3c0cdc17UL}};  /* PDCV_WIN_SET */
static const unsigned long kPdcvCodeAt[5] = {PDCV_FREEEDIT_CREATE, PDCV_PDC_CREATE, PDCV_PDC_SET, PDCV_WIN_GET,
                                             PDCV_WIN_SET};

enum { PDCV_OK = 0, PDCV_NO_SYMBOL, PDCV_OTHER_BUILD, PDCV_SLOT_CHANGED, PDCV_VIEW_TABLE, PDCV_CODE_FIRST };
/* Why the swap may not go in (PDCV_OK: it may): the two vtables' symbols (0: not found), the factory's create entry
 * now, the view's vtable words, the five functions' code (PDCV_CODE_FIRST + their index in kPdcvCode). */
static inline int pdcv_guard(unsigned long fvt, unsigned long pdc_vt, unsigned long slot, const unsigned long* vt_words,
                             const unsigned long* const* code) {
    if (!fvt || !pdc_vt) return PDCV_NO_SYMBOL;
    if (fvt != PDCV_FVT || pdc_vt != PDCV_PDC_VT) return PDCV_OTHER_BUILD;
    if (slot != PDCV_FREEEDIT_CREATE) return PDCV_SLOT_CHANGED;
    if (vt_words[PDCV_VT_SET / 4] != PDCV_PDC_SET || vt_words[PDCV_VT_WIN_GET / 4] != PDCV_WIN_GET ||
        vt_words[PDCV_VT_WIN_SET / 4] != PDCV_WIN_SET) return PDCV_VIEW_TABLE;
    for (int i = 0; i < 5; ++i)
        for (int k = 0; k < 4; ++k)
            if (code[i][k] != kPdcvCode[i][k]) return PDCV_CODE_FIRST + i;
    return PDCV_OK;
}

/* The page's patterns ("Next pattern"), one value per sensor property 78 + i. */
enum { PDCV_N = 12, PDCV_FIRST_ID = 78, PDCV_NEAR = 20, PDCV_HEIGHT = 300 };
enum { PDCV_PAT_GFORCE = 0, PDCV_PAT_SWEEP, PDCV_PAT_RAMP, PDCV_PAT_NEAR, PDCV_PAT_FAR, PDCV_PATS };
static inline unsigned pdcv_mod12(unsigned x) { return x - 12U * (unsigned)car_udiv(x, 12); }
static inline unsigned char pdcv_dist(unsigned near) {   /* 0..GF_FULL_UNITS near -> 255 (far) .. PDCV_NEAR */
    if (near > GF_FULL_UNITS) near = GF_FULL_UNITS;
    return (unsigned char)(255U - (unsigned)car_udiv((unsigned long)near * (255U - PDCV_NEAR), GF_FULL_UNITS));
}
/* step: seconds since the pattern began (sweep: sensor step % 12; ramp: all (step * 16) & 255). g-force: braking brings
 * the front row (0..5) near, speeding up the rear row (6..11); pushed right brings each row's right end (5, 11) near,
 * pushed left the left end (taken as left to right; the sweep shows the real order). */
static inline void pdcv_values(int pat, unsigned step, int lat, int lon, unsigned char* out) {
    for (int i = 0; i < PDCV_N; ++i) {
        unsigned char v = 255;
        if (pat == PDCV_PAT_NEAR) v = PDCV_NEAR;
        else if (pat == PDCV_PAT_SWEEP) v = (unsigned)i == pdcv_mod12(step) ? PDCV_NEAR : 255;
        else if (pat == PDCV_PAT_RAMP) v = (unsigned char)((step * 16U) & 255U);
        else if (pat == PDCV_PAT_GFORCE) {
            int j = i < 6 ? i : i - 6;
            int lg = i < 6 ? -lon : lon;
            unsigned near = lg > 0 ? (unsigned)lg : 0;
            unsigned a = (unsigned)(lat < 0 ? -lat : lat);
            if (a > GF_FULL_UNITS) a = GF_FULL_UNITS;
            unsigned side = (unsigned)car_udiv((unsigned long)a * (unsigned)(lat > 0 ? j : 5 - j), 5);
            if (side > near) near = side;
            v = pdcv_dist(near);
        }
        out[i] = v;
    }
}

/* The status sets ("Next status"): properties 92, 93, 91, 95. */
enum { PDCV_STATUS_N = 8 };
static const unsigned char kPdcvStatus[PDCV_STATUS_N][4] = {
    {3, 1, 1, 0}, {3, 0, 1, 0}, {1, 1, 1, 0}, {2, 1, 1, 0}, {0, 1, 1, 0}, {3, 1, 0, 0}, {3, 1, 1, 1}, {0, 0, 0, 0}};
static const unsigned char kPdcvStatusId[4] = {92, 93, 91, 95};

static inline unsigned pdcv_put(char* b, unsigned n, unsigned cap, const char* s) {
    while (*s && n + 1 < cap) b[n++] = *s++;
    return n;
}
static inline unsigned pdcv_num(char* b, unsigned n, unsigned cap, unsigned v) {
    char d[12]; int k = 0;
    do { unsigned q = (unsigned)car_udiv(v, 10); d[k++] = (char)('0' + v - q * 10); v = q; } while (v && k < 11);
    while (k && n + 1 < cap) b[n++] = d[--k];
    return n;
}
/* The page's status line: "sweep: sensor 2 (prop 79) - status 1: 92=3 93=1 91=1 95=0". */
static inline unsigned pdcv_text(char* b, unsigned cap, int pat, unsigned step, int status, int swapped) {
    unsigned n = 0;
    if (!cap) return 0;
    if (!swapped) n = pdcv_put(b, n, cap, "no parking view (big number shown)");
    else {
        if (pat == PDCV_PAT_SWEEP) {
            unsigned s = pdcv_mod12(step);
            n = pdcv_put(b, n, cap, "sweep: sensor "); n = pdcv_num(b, n, cap, s + 1);
            n = pdcv_put(b, n, cap, " (prop "); n = pdcv_num(b, n, cap, PDCV_FIRST_ID + s); n = pdcv_put(b, n, cap, ")");
        } else if (pat == PDCV_PAT_RAMP) {
            n = pdcv_put(b, n, cap, "ramp: all "); n = pdcv_num(b, n, cap, (step * 16U) & 255U);
        } else if (pat == PDCV_PAT_NEAR) n = pdcv_put(b, n, cap, "all near (20)");
        else if (pat == PDCV_PAT_FAR) n = pdcv_put(b, n, cap, "all far (255)");
        else n = pdcv_put(b, n, cap, "g-force");
        n = pdcv_put(b, n, cap, " - status "); n = pdcv_num(b, n, cap, (unsigned)status + 1); n = pdcv_put(b, n, cap, ":");
        for (int k = 0; k < 4; ++k) {
            n = pdcv_put(b, n, cap, " "); n = pdcv_num(b, n, cap, kPdcvStatusId[k]); n = pdcv_put(b, n, cap, "=");
            n = pdcv_num(b, n, cap, kPdcvStatus[status][k]);
        }
    }
    b[n] = 0;
    return n;
}

/* The view's window rect as getRect gives it, taken as x, y, width, height: a row's (height under h) made h tall. */
static inline int pdcv_grow(int* r, int h) {
    if (r[2] <= 0 || r[3] <= 0 || r[3] >= h) return 0;
    r[3] = h;
    return 1;
}

#endif
