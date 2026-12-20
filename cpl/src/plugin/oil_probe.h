/* Probe of HmiMain's oil-level graphic (test switch oilprobe.on): its widget, CPeerL6VehicleCheckOil (peer 1011 in
 * HmiMain B1107-501-1121A's peer list), takes its values as window properties: Vehicle Check sets properties 29 (a
 * state 0..4: which picture), 30 and 31 on it. The probe puts a logger in front of that setter (one vtable entry) and
 * logs each property's first value and each change, to learn what they mean. Freestanding: no libc, no division.
 * Included by cpl_hmi.cpp only; host test bmw-cic-mmi-notes/tests/oil_probe_test.c. */
#ifndef CPL_OIL_PROBE_H
#define CPL_OIL_PROBE_H

/* HmiMain B1107-501-1121A. The class's vtable group (dlsym "_ZTV22CPeerL6VehicleCheckOil") has the IPeerWindow
 * sub-vtable at +164; its entry 23 (+8 +92) is the property setter's thunk (this -= 4, then a jump through r12, which
 * holds HmiMain's GOT only when HmiMain calls it): the logger calls the setter itself, which sets up its own r12. */
#define OILP_VTABLE_SYM "_ZTV22CPeerL6VehicleCheckOil"
#define OILP_VTABLE 0x091f30f0UL
#define OILP_SLOT_ADDR(vt) ((vt) + 164UL + 8UL + 92UL)
#define OILP_THUNK 0x08a7b9c4UL
#define OILP_REAL 0x08a7b9d4UL
#define OILP_THUNK_ADJ 4
static const unsigned long kOilpThunkCode[3] = {0xd30274fcUL, 0x432b33ccUL, 0x00090009UL};
static const unsigned long kOilpRealCode[3] = {0x2f962f86UL, 0x2fe62fc6UL, 0xc70f4f22UL};

enum { OILP_OK = 0, OILP_NO_VTABLE, OILP_OTHER_BUILD, OILP_SLOT_CHANGED, OILP_THUNK_CODE, OILP_REAL_CODE };

/* vt: the vtable symbol's address; slot: the entry's word; thunk, real: the first 3 code words at OILP_THUNK and
 * OILP_REAL. OILP_OK only when everything is this build's. */
static int oilp_guard(unsigned long vt, unsigned long slot, const unsigned long* thunk, const unsigned long* real) {
    if (!vt) return OILP_NO_VTABLE;
    if (vt != OILP_VTABLE) return OILP_OTHER_BUILD;
    if (slot != OILP_THUNK) return OILP_SLOT_CHANGED;
    for (int i = 0; i < 3; ++i) if (thunk[i] != kOilpThunkCode[i]) return OILP_THUNK_CODE;
    for (int i = 0; i < 3; ++i) if (real[i] != kOilpRealCode[i]) return OILP_REAL_CODE;
    return OILP_OK;
}

/* The log filter: ids below OILP_IDS remembered (first value and changes logged), others logged on every call;
 * at most OILP_MAX_LINES lines in all. */
enum { OILP_IDS = 64, OILP_MAX_LINES = 400 };
struct OilpLog { long last[OILP_IDS]; unsigned char seen[OILP_IDS]; unsigned long calls; int lines; };
static void oilp_reset(struct OilpLog* lg) {
    for (int i = 0; i < OILP_IDS; ++i) { lg->last[i] = 0; lg->seen[i] = 0; }
    lg->calls = 0; lg->lines = 0;
}
/* 1: log this call. */
static int oilp_note(struct OilpLog* lg, unsigned id, long v) {
    ++lg->calls;
    if (lg->lines >= OILP_MAX_LINES) return 0;
    if (id < OILP_IDS) {
        if (lg->seen[id] && lg->last[id] == v) return 0;
        lg->seen[id] = 1; lg->last[id] = v;
    }
    ++lg->lines;
    return 1;
}

#endif
