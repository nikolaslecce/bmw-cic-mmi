/* The "Car data" page's sources in HmiMain B1107-501-1121A (E60 LCI), read from BMW's Car Data Service (CCdsProperty*):
 * each reading's signal, field and scaling are the ones BMW's own CDS code uses (its value method, vtable entry 10, named
 * in each line with the getter that reads the field). Included by cpl_hmi.cpp only, after kDarkCode1121A and car_data.h.
 * Checked against HmiMain by bmw-cic-mmi-notes/tools/check_car_sigs.py. No VIN, no location: CDS has them
 * (CCdsPropertyVIN, CCdsPropertyGPS*); nothing here reads them.
 *
 * Units: the iDrive's own choices (CPxyManMachineInterface::CCurrentUnits, 1-based as HmiMain's date unit is) for
 * temperature, distance and fuel; without them, the units the car itself shows in (the cluster's temperature unit, the
 * on-board computer's speed and consumption units). The on-board computer's averages come in the unit the car shows
 * them in, with that unit's code beside them, and are shown as they are. */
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
enum { CAR_SIG_ENGINE_TEMP, CAR_SIG_ENGINE_SPEED, CAR_SIG_CAR_SPEED, CAR_SIG_CAR_SPEED2, CAR_SIG_GEARBOX, CAR_SIG_MILEAGE,
       CAR_SIG_TEMP_EXT, CAR_SIG_KOMBI_DISPLAY, CAR_SIG_RANGE_TANK, CAR_SIG_BC_AVERAGE, CAR_SIG_UNITS, CAR_SIG_N };
static const CarSig kCarSig1121A[CAR_SIG_N] = {
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle18CEngineTemperatureE", 18556, 0xcb8},     /* ctor at 0x08cde888, add 0x08cc61d6 */
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle12CEngineSpeedE", 19336, 0xcbe},           /* ctor at 0x08cde840, add 0x08cc622a */
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle9CCarSpeedE", 3036, 0x221},                /* ctor at 0x08cdf11a, add 0x08cc53f4 */
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle10CCarSpeed2E", 7280, 0x621},              /* ctor at 0x08cdee96, add 0x08cc580e */
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle8CGearBoxE", 3700, 0x228},                 /* ctor at 0x08cdf0de, add 0x08cc551a */
    {CAR_PX_VEHICLE, "_ZTVN11CPxyVehicle10CMileageKME", 16828, 0xca0},             /* ctor at 0x08cde924, add 0x08cc605e */
    {CAR_PX_CLIMATE, "_ZTVN11CPxyClimate20CTemperatureExteriorE", 3988, 0x256},    /* ctor at 0x08b9bc6c, add 0x08b96824 */
    {CAR_PX_KOMBI, "_ZTVN18CPxyKombiInterface21CKombiExternalDisplayE", 3268, 0x504}, /* ctor at 0x08be7b24, add 0x08bdfa74 */
    {CAR_PX_KOMBI, "_ZTVN18CPxyKombiInterface16CRangeTankStatusE", 4320, 0x512},   /* ctor at 0x08be7ac4, add 0x08bdfae4 */
    {CAR_PX_KOMBI, "_ZTVN18CPxyKombiInterface20CBordcomputerAverageE", 3908, 0x509}, /* ctor at 0x08be7ae8, add 0x08bdfaba */
    {CAR_PX_MMI, "_ZTVN23CPxyManMachineInterface13CCurrentUnitsE", 2136, 0x202},   /* ctor at 0x08bec3dc, add 0x08be8d5c */
};

/* Raw codes to car_data.h's: gear 1 N, 2 R, 3 P, 5.. D1..D12; units 1-based. */
static const signed char kCarGear[17] = {-1, CAR_GEAR_N, CAR_GEAR_R, CAR_GEAR_P, -1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
static const signed char kCarUnit12[3] = {-1, 0, 1};       /* temperature 1 °C 2 °F; distance 1 km 2 mi; speed 1 km/h 2 mph */
static const signed char kCarUnitVol[4] = {-1, CAR_VOL_L, CAR_VOL_UK_GAL, CAR_VOL_US_GAL};               /* 1 L, 2 UK, 3 US */
static const signed char kCarUnitCons[5] = {-1, CAR_CONS_L100, CAR_CONS_MPG_UK, CAR_CONS_MPG_US, CAR_CONS_KM_L};
static const signed char kCarKombiDegC[2] = {1, -1};       /* the cluster's outside temperature: unit 1 is °F */
static const signed char kCarKombiDegF[2] = {-1, 1};
static const signed char kCarKombiUnit[2] = {0, 1};        /* the cluster's temperature unit as CAR_U_TEMP: 0 °C, 1 °F */
static const signed char kCarConsVol[5] = {-1, CAR_VOL_L, CAR_VOL_UK_GAL, CAR_VOL_US_GAL, CAR_VOL_L};   /* by the BC's unit */

#define CAR_NO_WHEN {0, 0, 0, 0, 0, 0, 0, 0, 0}
/* The first source of a reading with a value wins. Fields: {off, size, sgn, mul, div, add, none, map, map_n}. */
static const CarSrc kCarSrc1121A[] = {
    {CAR_ENGINE_TEMP, CAR_SIG_ENGINE_TEMP, {124, 1, 0, 10, 1, -480, 0xffUL, 0, 0}, CAR_NO_WHEN},   /* get 0x08cd3c04, cds 0x08e1b938: raw-48 °C */
    {CAR_OIL_TEMP, CAR_SIG_ENGINE_TEMP, {125, 1, 0, 10, 1, -480, 0xffUL, 0, 0}, CAR_NO_WHEN},      /* get 0x08cd3c54, cds 0x08e1b938: raw-48 °C */
    {CAR_OUTSIDE_TEMP, CAR_SIG_TEMP_EXT, {124, 1, 0, 5, 1, -400, 0xffUL, 0, 0}, CAR_NO_WHEN},      /* get 0x08b991fc, cds 0x08e1e2cc: raw*0.5-40 °C */
    {CAR_OUTSIDE_TEMP, CAR_SIG_KOMBI_DISPLAY, {128, 2, 0, 5, 1, -400, 0xffffUL, 0, 0},             /* get 0x08be1e2c, cds 0x08e1e398: raw*0.5-40 */
     {132, 4, 0, 1, 1, 0, 0, kCarKombiDegC, 2}},                                                  /* get 0x08be1e7c: unit, 1 = °F */
    {CAR_OUTSIDE_TEMP, CAR_SIG_KOMBI_DISPLAY, {128, 2, 0, 25, 9, -400, 0xffffUL, 0, 0},            /* get 0x08be1e2c, cds 0x08e1e398: (raw*0.5-40-32)*5/9 */
     {132, 4, 0, 1, 1, 0, 0, kCarKombiDegF, 2}},                                                  /* get 0x08be1e7c */
    {CAR_FUEL, CAR_SIG_RANGE_TANK, {132, 1, 0, 10, 1, 0, 0xffUL, 0, 0}, CAR_NO_WHEN},              /* get 0x08be3218, cds 0x08e1fe9c: tanklevel, L */
    {CAR_RANGE, CAR_SIG_RANGE_TANK, {140, 2, 0, 1, 1, 0, 0xffffUL, 0, 0}, CAR_NO_WHEN},            /* get 0x08be32b8, cds 0x08e1fe9c: range, km */
    {CAR_AVG_CONS, CAR_SIG_BC_AVERAGE, {130, 2, 0, 1, 1, 0, 0xffdUL, 0, 0}, CAR_NO_WHEN},          /* get 0x08be2af0, cds 0x08e20990: raw*0.1, raw <= 0xffc */
    {CAR_U_CONS, CAR_SIG_BC_AVERAGE, {140, 4, 0, 1, 1, 0, 0, kCarUnitCons, 5}, CAR_NO_WHEN},       /* get 0x08be2be0, cds 0x08e20990: its unit */
    {CAR_AVG_SPEED, CAR_SIG_BC_AVERAGE, {126, 2, 0, 1, 1, 0, 0xffdUL, 0, 0}, CAR_NO_WHEN},         /* get 0x08be2a50, cds 0x08e20ab4: raw*0.1, raw <= 0xffc */
    {CAR_U_SPEED, CAR_SIG_BC_AVERAGE, {136, 4, 0, 1, 1, 0, 0, kCarUnit12, 3}, CAR_NO_WHEN},        /* get 0x08be2b90, cds 0x08e20ab4: its unit */
    {CAR_RPM, CAR_SIG_ENGINE_SPEED, {124, 2, 0, 1, 4, 0, 0xffffUL, 0, 0}, CAR_NO_WHEN},            /* get 0x08cd466c, cds 0x08e1b798: raw>>2 */
    {CAR_SPEED, CAR_SIG_CAR_SPEED, {124, 2, 0, 1, 1, 0, 0xffffUL, 0, 0}, CAR_NO_WHEN},             /* get 0x08cc72a8, cds 0x08e1a7f0: raw/10 km/h */
    {CAR_SPEED, CAR_SIG_CAR_SPEED2, {124, 2, 0, 10, 64, 0, 0xffffUL, 0, 0}, CAR_NO_WHEN},          /* get 0x08cca544, cds 0x08e1a8b4: raw>>6 km/h */
    {CAR_GEAR, CAR_SIG_GEARBOX, {124, 4, 0, 1, 1, 0, 0, kCarGear, 17}, CAR_NO_WHEN},               /* get 0x08cc7ab4, cds 0x08e1bc60 */
    {CAR_MILEAGE, CAR_SIG_MILEAGE, {124, 4, 0, 1, 1, 0, 0xffffffffUL, 0, 0}, CAR_NO_WHEN},         /* get 0x08cd24d8, cds 0x08e1bf28: km */
    {CAR_U_TEMP, CAR_SIG_UNITS, {132, 4, 0, 1, 1, 0, 0, kCarUnit12, 3}, CAR_NO_WHEN},              /* get 0x08be9c2c, cds 0x08e20464: temperature */
    {CAR_U_DIST, CAR_SIG_UNITS, {144, 4, 0, 1, 1, 0, 0, kCarUnit12, 3}, CAR_NO_WHEN},              /* get 0x08be9d1c, cds 0x08e20464: distance */
    {CAR_U_VOL, CAR_SIG_UNITS, {140, 4, 0, 1, 1, 0, 0, kCarUnitVol, 4}, CAR_NO_WHEN},              /* get 0x08be9ccc, cds 0x08e20464: fuel */
    /* Without the iDrive's own (its units proxy may not be connected, as on Nik's E70): the units the car shows in, from
       the cluster's outside temperature and the on-board computer's averages (mph -> miles, mpg US -> US gallons). */
    {CAR_U_TEMP, CAR_SIG_KOMBI_DISPLAY, {132, 4, 0, 1, 1, 0, 0, kCarKombiUnit, 2}, CAR_NO_WHEN},   /* get 0x08be1e7c, cds 0x08e1e398: 1 = °F */
    {CAR_U_DIST, CAR_SIG_BC_AVERAGE, {136, 4, 0, 1, 1, 0, 0, kCarUnit12, 3}, CAR_NO_WHEN},         /* get 0x08be2b90, cds 0x08e20ab4: speed unit */
    {CAR_U_VOL, CAR_SIG_BC_AVERAGE, {140, 4, 0, 1, 1, 0, 0, kCarConsVol, 5}, CAR_NO_WHEN},         /* get 0x08be2be0, cds 0x08e20990: consumption unit */
};
#endif
