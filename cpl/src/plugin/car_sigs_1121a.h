/* The Performance page's sources in HmiMain B1107-501-1121A (E60 LCI), read from BMW's Car Data Service (CCdsProperty*):
 * each reading's signal, field and scaling are the ones BMW's own CDS code uses (its value method, vtable entry 10, named
 * in each line with the getter that reads the field). Included by cpl_hmi.cpp only, after kDarkCode1121A and car_data.h.
 * Checked against HmiMain by bmw-cic-mmi-notes/tools/check_car_sigs.py. No VIN, no location: CDS has them
 * (CCdsPropertyVIN, CCdsPropertyGPS*); nothing here reads them.
 *
 * Distance unit: the iDrive's own choice (CPxyManMachineInterface::CCurrentUnits, 1-based as HmiMain's date unit is);
 * without it, the one the on-board computer shows its average speed in. */
#ifndef CPL_CAR_SIGS_1121A_H
#define CPL_CAR_SIGS_1121A_H

enum { CAR_PX_VEHICLE, CAR_PX_CLIMATE, CAR_PX_KOMBI, CAR_PX_MMI, CAR_PX_N };
struct CarProxy { const char* vt; DarkCode get; };      /* vtable symbol; getInstance(0) with its fingerprint */
struct CarSig { unsigned char proxy; const char* vt; unsigned short at; unsigned short fn; };

/* getInstance(int): the registry's proxy of that type, dynamic_cast to it (the vehicle one is kDarkCode1121A[0]). */
static const CarProxy kCarProxy1121A[CAR_PX_N] = {
    {"_ZTV11CPxyVehicle", {0x08cc643cUL, 0x3a, 0x983eb645u}},
    {"_ZTV11CPxyClimate", {0x08b969f4UL, 0x3a, 0x39b45cb1u}},
    {"_ZTV18CPxyKombiInterface", {0x08bdfd48UL, 0x3a, 0xf3ddadc0u}},
    {"_ZTV23CPxyManMachineInterface", {0x08be9120UL, 0x3a, 0xce1fa6a8u}},
};

/* Where each signal is in its proxy (the proxy's constructor), and the function HmiMain adds for it on some codings
 * (its add call; added here the same way when HmiMain did not, as dark mode does for C31). */
enum { CAR_SIG_CAR_SPEED, CAR_SIG_CAR_SPEED2, CAR_SIG_GEARBOX, CAR_SIG_BC_AVERAGE, CAR_SIG_UNITS, CAR_SIG_N };
static const CarSig kCarSig1121A[CAR_SIG_N] = {
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle9CCarSpeedE", 3036, 0x221},                /* ctor at 0x08cdf11a, add 0x08cc53f4 */
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle10CCarSpeed2E", 7280, 0x621},              /* ctor at 0x08cdee96, add 0x08cc580e */
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle8CGearBoxE", 3700, 0x228},                 /* ctor at 0x08cdf0de, add 0x08cc551a */
    {CAR_PX_KOMBI, "_ZTVN18CPxyKombiInterface20CBordcomputerAverageE", 3908, 0x509}, /* ctor at 0x08be7ae8, add 0x08bdfaba */
    {CAR_PX_MMI, "_ZTVN23CPxyManMachineInterface13CCurrentUnitsE", 2136, 0x202},   /* ctor at 0x08bec3dc, add 0x08be8d5c */
};

/* Raw codes to car_data.h's: gear 1 N, 2 R, 3 P, 5.. D1..D12; the units 1-based (1 km or km/h, 2 miles or mph). */
static const signed char kCarGear[17] = {-1, CAR_GEAR_N, CAR_GEAR_R, CAR_GEAR_P, -1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
static const signed char kCarUnit12[3] = {-1, 0, 1};

#define CAR_NO_WHEN {0, 0, 0, 0, 0, 0, 0, 0, 0}
/* The first source of a reading with a value wins. Fields: {off, size, sgn, mul, div, add, none, map, map_n}. */
static const CarSrc kCarSrc1121A[] = {
    {CAR_SPEED, CAR_SIG_CAR_SPEED, {124, 2, 0, 1, 1, 0, 0xffffUL, 0, 0}, CAR_NO_WHEN},             /* get 0x08cc72a8, cds 0x08e1a7f0: raw/10 km/h */
    {CAR_SPEED, CAR_SIG_CAR_SPEED2, {124, 2, 0, 10, 64, 0, 0xffffUL, 0, 0}, CAR_NO_WHEN},          /* get 0x08cca544, cds 0x08e1a8b4: raw>>6 km/h */
    {CAR_GEAR, CAR_SIG_GEARBOX, {124, 4, 0, 1, 1, 0, 0, kCarGear, 17}, CAR_NO_WHEN},               /* get 0x08cc7ab4, cds 0x08e1bc60 */
    {CAR_U_DIST, CAR_SIG_UNITS, {144, 4, 0, 1, 1, 0, 0, kCarUnit12, 3}, CAR_NO_WHEN},              /* get 0x08be9d1c, cds 0x08e20464: distance */
    /* Without the iDrive's own (its units proxy may not be connected, as on Nik's E70): the average speed's unit. */
    {CAR_U_DIST, CAR_SIG_BC_AVERAGE, {136, 4, 0, 1, 1, 0, 0, kCarUnit12, 3}, CAR_NO_WHEN},         /* get 0x08be2b90, cds 0x08e20ab4: speed unit */
};
#endif
