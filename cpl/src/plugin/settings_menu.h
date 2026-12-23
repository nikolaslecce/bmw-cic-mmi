/* The settings menus under the Settings page: what each of their buttons is, what it shows and what pressing it does.
 *
 *   Settings (30)       ... Dark mode, then Buttons, Display, Advanced
 *     Buttons (70)        iDrive keys, Steering wheel, NAV outside CarPlay
 *       iDrive keys (71)    MENU, OPTION, MEDIA, RADIO, TEL, NAV, BACK, |<< >>|      buttons.txt, one press: the next action
 *       Steering wheel (72) voice, phone, skip, scroll wheel (turned, pushed, held,
 *                           direction); phone list (a checkbox)                     buttons.txt, the same
 *       NAV outside (73)    BMW navigation, CarPlay Maps, Now Playing, Phone, Music  buttons.txt nav_outside, one chosen
 *     Display (74)        Frame rate, Driver's side (each with its value)
 *       Frame rate (75)     10, 15, 20, 25, 30 fps                                   maxfps.txt
 *       Driver's side (76)  left-hand drive, right-hand drive                        drive.txt
 *     Advanced (77)       About, Diagnostics, Workarounds, Buttons to defaults (pressed twice)
 *                         Log level: Info / Debugging                              loglevel.txt, a press turns it over
 *                         Log size limit: 1, 5, 10, 20 MB (all logs together)      logsize.txt, a press takes the next
 *       About (78)          version, HmiMain build, certificate, name, CIC language  (lines; a press sends them again)
 *       Diagnostics (79)    CarPlay, picture, sound, call, auto-open, last end       (lines; a press reads them again)
 *       Workarounds (80)    nosvs.on, carsurvey.on (checkboxes)
 *
 * Every value is one of the files the stick's CPLSET/ also sets, read where it always was: buttons.txt, maxfps.txt and
 * drive.txt at each Connect, nosvs.on at the CIC's start, carsurvey.on when the Performance page opens. nav_outside also at
 * once, as the Settings page's "NAV opens CarPlay" does (cpl_hmi.cpp). loglevel.txt and logsize.txt at once too
 * (cpl_log.c), for cicaalive.log at the next Connect.
 *
 * Plain C for gcc 3.3.5 C++ (SH4) and host C tests: no HmiMain calls, no file I/O (cpl_hmi.cpp reads and writes the
 * files), no libc, no division, no struct copies. Every ID here is in CPPlugin.xml (the host test checks them). */
#ifndef CPL_SETTINGS_MENU_H
#define CPL_SETTINGS_MENU_H

#include "cpl_messages.h"
#include "cpl_paths.h"
#include "cpl_buttons.h"

/* Every raAction of the menus is in this block, which CPPlugin.cpp registers whole (each to cicplay_hmi_menu). */
enum { MENU_ACTION_FIRST = 800, MENU_ACTION_LAST = 845 };
/* The Settings page (30) itself, where the first three items are: its other buttons are not ours. */
enum { MENU_SETTINGS_STATE = 30 };

enum MenuPage {
    MP_BUTTONS, MP_IDRIVE, MP_WHEEL, MP_NAVOUT, MP_DISPLAY, MP_FPS, MP_DRIVE, MP_ADVANCED, MP_ABOUT, MP_DIAG,
    MP_SWITCHES, MP_COUNT,
    MP_SETTINGS = MP_COUNT   /* items on the Settings page (30) */
};
/* Each page: its hmiState, the actionEvent that opens it (CPPlugin.xml: actionEvent -> hmiAction -> the state), and the
 * model of the line under its buttons (0: none). */
struct MenuPageIds { unsigned short state, event, line; };
static const struct MenuPageIds kMenuPages[MP_COUNT] = {
    {70, 870, 906},   /* Buttons */
    {71, 871, 915},   /* iDrive keys */
    {72, 872, 924},   /* Steering wheel */
    {73, 873, 930},   /* NAV outside CarPlay */
    {74, 874, 0},     /* Display */
    {75, 875, 938},   /* Frame rate */
    {76, 876, 941},   /* Driver's side */
    {77, 877, 946},   /* Advanced */
    {78, 878, 0},     /* About */
    {79, 879, 0},     /* Diagnostics */
    {80, 880, 960},   /* Workarounds */
};

enum MenuKind {
    MK_OPEN,        /* opens page arg */
    MK_KEY,         /* a key of buttons.txt (kMenuKeys[arg]): each press sets its next action */
    MK_WHEEL_DIR,   /* buttons.txt mfl_wheel_inverted: normal / reversed */
    MK_CALL_LIST,   /* buttons.txt call_list: on / off (a checkbox) */
    MK_NAVOUT,      /* buttons.txt nav_outside = action arg */
    MK_FPS,         /* maxfps.txt = arg */
    MK_DRIVE,       /* drive.txt = arg (0 left-hand drive, 1 right-hand drive) */
    MK_SWITCH,      /* switch file arg (MENU_SW_*): there or not (a checkbox) */
    MK_LOG_LEVEL,   /* loglevel.txt: Info / Debugging */
    MK_LOG_SIZE,    /* logsize.txt: 1, 5, 10, 20 MB */
    MK_RESET,       /* buttons.txt to the defaults (put aside): on the second press within MENU_RESET_MS */
    MK_ABOUT,       /* line arg (MA_*) of About; any of them sends them all again */
    MK_DIAG         /* line arg (MD_*) of Diagnostics; any of them reads them all again */
};
enum { MENU_SW_NOSVS, MENU_SW_SURVEY, MENU_SW_COUNT };
enum { MA_VERSION, MA_HMIMAIN, MA_CERT, MA_NAME, MA_LANG, MA_COUNT };
enum { MD_CARPLAY, MD_PICTURE, MD_SOUND, MD_CALL, MD_AUTO, MD_LAST, MD_COUNT };
enum { MENU_RESET_MS = 8000 };

/* A key of buttons.txt and the actions a press goes through, in order (n of them). stock_none: the car does nothing
 * with it there (shown "Nothing" rather than "BMW"). */
struct MenuKey { unsigned char btn, stock_none, n, acts[4]; };
enum {
    MKEY_MENU, MKEY_OPTION, MKEY_MEDIA, MKEY_RADIO, MKEY_TEL, MKEY_NAV, MKEY_BACK, MKEY_PANEL,
    MKEY_VOICE, MKEY_MFL_TEL, MKEY_MFL_SKIP, MKEY_WHEEL, MKEY_WHEEL_PUSH, MKEY_WHEEL_HOLD, MKEY_COUNT
};
static const struct MenuKey kMenuKeys[MKEY_COUNT] = {
    {CPL_BTN_MENU, 0, 3, {CPL_ACT_HOME, CPL_ACT_CIC_HOME, CPL_ACT_STOCK, 0}},
    {CPL_BTN_OPTION, 0, 3, {CPL_ACT_CIC_HOME, CPL_ACT_HOME, CPL_ACT_STOCK, 0}},
    {CPL_BTN_MEDIA, 0, 3, {CPL_ACT_NOW_PLAYING, CPL_ACT_MUSIC, CPL_ACT_STOCK, 0}},
    {CPL_BTN_RADIO, 0, 3, {CPL_ACT_STOCK, CPL_ACT_NOW_PLAYING, CPL_ACT_MUSIC, 0}},
    {CPL_BTN_TEL, 0, 3, {CPL_ACT_PHONE, CPL_ACT_CALL, CPL_ACT_STOCK, 0}},
    {CPL_BTN_NAV, 0, 2, {CPL_ACT_MAPS, CPL_ACT_STOCK, 0, 0}},
    {CPL_BTN_BACK, 1, 2, {CPL_ACT_BACK, CPL_ACT_HOME, 0, 0}},
    {CPL_BTN_PANEL_SKIP, 0, 2, {CPL_ACT_SKIP, CPL_ACT_STOCK, 0, 0}},
    {CPL_BTN_MFL_VOICE, 0, 2, {CPL_ACT_SIRI, CPL_ACT_STOCK, 0, 0}},
    {CPL_BTN_MFL_TEL, 0, 3, {CPL_ACT_CALL, CPL_ACT_CALL_ONLY, CPL_ACT_STOCK, 0}},
    {CPL_BTN_MFL_SKIP, 0, 3, {CPL_ACT_SKIP, CPL_ACT_KNOB, CPL_ACT_STOCK, 0}},
    {CPL_BTN_MFL_WHEEL, 0, 3, {CPL_ACT_SKIP, CPL_ACT_KNOB, CPL_ACT_STOCK, 0}},
    {CPL_BTN_MFL_WHEEL_PRESS, 0, 3, {CPL_ACT_PLAY_PAUSE, CPL_ACT_SELECT, CPL_ACT_STOCK, 0}},
    {CPL_BTN_MFL_WHEEL_HOLD, 1, 4, {CPL_ACT_STOCK, CPL_ACT_BACK, CPL_ACT_SIRI, CPL_ACT_HOME}},
};

/* A button of a menu: its raAction, the model of its text, the model of its tick when it is a checkbox (a raBoolModel,
 * CPL_MODEL_TICK_FIRST..LAST; 0: a button), the page it is on, what it is and its English text (for a key the name
 * printed on it, or the button's name). */
struct MenuItem { unsigned short action, model, tick; unsigned char page, kind, arg; const char* en; };
static const struct MenuItem kMenuItems[] = {
    {800, 900, 0, MP_SETTINGS, MK_OPEN, MP_BUTTONS, CPL_MSG_MENU_BUTTONS},
    {801, 901, 0, MP_SETTINGS, MK_OPEN, MP_DISPLAY, CPL_MSG_MENU_DISPLAY},
    {802, 902, 0, MP_SETTINGS, MK_OPEN, MP_ADVANCED, CPL_MSG_MENU_ADVANCED},
    {803, 903, 0, MP_BUTTONS, MK_OPEN, MP_IDRIVE, CPL_MSG_MENU_IDRIVE},
    {804, 904, 0, MP_BUTTONS, MK_OPEN, MP_WHEEL, CPL_MSG_MENU_WHEEL},
    {805, 905, 0, MP_BUTTONS, MK_OPEN, MP_NAVOUT, CPL_MSG_MENU_NAVOUT},
    {806, 907, 0, MP_IDRIVE, MK_KEY, MKEY_MENU, "MENU"},
    {807, 908, 0, MP_IDRIVE, MK_KEY, MKEY_OPTION, "OPTION"},
    {808, 909, 0, MP_IDRIVE, MK_KEY, MKEY_MEDIA, "MEDIA"},
    {809, 910, 0, MP_IDRIVE, MK_KEY, MKEY_RADIO, "RADIO"},
    {810, 911, 0, MP_IDRIVE, MK_KEY, MKEY_TEL, "TEL"},
    {811, 912, 0, MP_IDRIVE, MK_KEY, MKEY_NAV, "NAV"},
    {812, 913, 0, MP_IDRIVE, MK_KEY, MKEY_BACK, "BACK"},
    {813, 914, 0, MP_IDRIVE, MK_KEY, MKEY_PANEL, "|<< >>|"},
    {814, 916, 0, MP_WHEEL, MK_KEY, MKEY_VOICE, CPL_MSG_MENU_VOICE},
    {815, 917, 0, MP_WHEEL, MK_KEY, MKEY_MFL_TEL, CPL_MSG_MENU_MFL_TEL},
    {816, 918, 0, MP_WHEEL, MK_KEY, MKEY_MFL_SKIP, CPL_MSG_MENU_MFL_SKIP},
    {817, 919, 0, MP_WHEEL, MK_KEY, MKEY_WHEEL, CPL_MSG_MENU_WHEEL_TURN},
    {818, 920, 0, MP_WHEEL, MK_KEY, MKEY_WHEEL_PUSH, CPL_MSG_MENU_WHEEL_PUSH},
    {819, 921, 0, MP_WHEEL, MK_KEY, MKEY_WHEEL_HOLD, CPL_MSG_MENU_WHEEL_HOLD},
    {820, 922, 0, MP_WHEEL, MK_WHEEL_DIR, 0, CPL_MSG_MENU_WHEEL_DIR},
    {821, 923, 973, MP_WHEEL, MK_CALL_LIST, 0, CPL_MSG_MENU_CALL_LIST},
    {822, 925, 0, MP_NAVOUT, MK_NAVOUT, CPL_ACT_STOCK, CPL_MSG_NAV_BMW},
    {823, 926, 0, MP_NAVOUT, MK_NAVOUT, CPL_ACT_MAPS, CPL_MSG_NAV_MAPS},
    {824, 927, 0, MP_NAVOUT, MK_NAVOUT, CPL_ACT_NOW_PLAYING, CPL_MSG_ACT_NOW_PLAYING},
    {825, 928, 0, MP_NAVOUT, MK_NAVOUT, CPL_ACT_PHONE, CPL_MSG_ACT_PHONE},
    {826, 929, 0, MP_NAVOUT, MK_NAVOUT, CPL_ACT_MUSIC, CPL_MSG_ACT_MUSIC},
    {827, 931, 0, MP_DISPLAY, MK_OPEN, MP_FPS, CPL_MSG_MENU_FPS},
    {828, 932, 0, MP_DISPLAY, MK_OPEN, MP_DRIVE, CPL_MSG_MENU_DRIVE},
    {829, 933, 0, MP_FPS, MK_FPS, 10, ""},
    {830, 934, 0, MP_FPS, MK_FPS, 15, ""},
    {831, 935, 0, MP_FPS, MK_FPS, 20, ""},
    {832, 936, 0, MP_FPS, MK_FPS, 25, ""},
    {833, 937, 0, MP_FPS, MK_FPS, 30, ""},
    {834, 939, 0, MP_DRIVE, MK_DRIVE, 0, CPL_MSG_DRIVE_LHD},
    {835, 940, 0, MP_DRIVE, MK_DRIVE, 1, CPL_MSG_DRIVE_RHD},
    {836, 942, 0, MP_ADVANCED, MK_OPEN, MP_ABOUT, CPL_MSG_MENU_ABOUT},
    {837, 943, 0, MP_ADVANCED, MK_OPEN, MP_DIAG, CPL_MSG_MENU_DIAG},
    {838, 944, 0, MP_ADVANCED, MK_OPEN, MP_SWITCHES, CPL_MSG_MENU_SWITCHES},
    {839, 945, 0, MP_ADVANCED, MK_RESET, 0, CPL_MSG_MENU_RESET},
    {844, 961, 0, MP_ADVANCED, MK_LOG_LEVEL, 0, CPL_MSG_MENU_LOG_LEVEL},
    {845, 962, 0, MP_ADVANCED, MK_LOG_SIZE, 0, CPL_MSG_MENU_LOG_SIZE},
    {840, 947, 0, MP_ABOUT, MK_ABOUT, MA_VERSION, CPL_MSG_INFO_VERSION},
    {840, 948, 0, MP_ABOUT, MK_ABOUT, MA_HMIMAIN, CPL_MSG_INFO_HMIMAIN},
    {840, 949, 0, MP_ABOUT, MK_ABOUT, MA_CERT, CPL_MSG_INFO_CERT},
    {840, 950, 0, MP_ABOUT, MK_ABOUT, MA_NAME, CPL_MSG_INFO_NAME},
    {840, 951, 0, MP_ABOUT, MK_ABOUT, MA_LANG, CPL_MSG_INFO_LANG},
    {841, 952, 0, MP_DIAG, MK_DIAG, MD_CARPLAY, CPL_MSG_DIAG_CARPLAY},
    {841, 953, 0, MP_DIAG, MK_DIAG, MD_PICTURE, CPL_MSG_DIAG_PICTURE},
    {841, 954, 0, MP_DIAG, MK_DIAG, MD_SOUND, CPL_MSG_DIAG_SOUND},
    {841, 955, 0, MP_DIAG, MK_DIAG, MD_CALL, CPL_MSG_DIAG_CALL},
    {841, 956, 0, MP_DIAG, MK_DIAG, MD_AUTO, CPL_MSG_BTN_AUTO},
    {841, 957, 0, MP_DIAG, MK_DIAG, MD_LAST, CPL_MSG_DIAG_LAST},
    {842, 958, 974, MP_SWITCHES, MK_SWITCH, MENU_SW_NOSVS, CPL_MSG_SW_NOSVS},
    {843, 959, 975, MP_SWITCHES, MK_SWITCH, MENU_SW_SURVEY, CPL_MSG_SW_SURVEY},
};
enum { MENU_ITEMS = sizeof kMenuItems / sizeof kMenuItems[0] };

/* The first item with this action (About's and Diagnostics' lines share one each), or 0. */
static const struct MenuItem* menu_item(int action) {
    unsigned i;
    for (i = 0; i < MENU_ITEMS; ++i)
        if (kMenuItems[i].action == action) return &kMenuItems[i];
    return 0;
}

/* ---- keys ---- */
/* CarPlay's page keeps a key out to the CIC: MENU is the car's own, or some key leaves to the CIC menu (cic_home).
 * With btn set to act instead of what cfg says (btn -1: as cfg is). */
static int menu_exit_ok(const struct CplButtonConfig* cfg, int btn, int act) {
    int i, menu = btn == CPL_BTN_MENU ? act : (int)cfg->action[CPL_BTN_MENU];
    if (menu == CPL_ACT_STOCK) return 1;
    for (i = 0; i < CPL_BTN_COUNT; ++i)
        if ((i == btn ? act : (int)cfg->action[i]) == CPL_ACT_CIC_HOME) return 1;
    return 0;
}
/* The action a press of key k sets: the one after the one cfg has in its list (the first, when cfg's is not in it).
 * One that would take the last way out to the CIC away (menu_exit_ok, when there is one now) is passed over, and
 * *passed set. -1: no other action can be set. */
static int menu_key_next(const struct CplButtonConfig* cfg, int k, int* passed) {
    const struct MenuKey* key = &kMenuKeys[k];
    int cur = (int)cfg->action[key->btn], at = -1, i, ok_now = menu_exit_ok(cfg, -1, 0);
    *passed = 0;
    for (i = 0; i < key->n; ++i)
        if (key->acts[i] == cur) at = i;
    for (i = 1; i <= key->n; ++i) {
        int j = at + i, act;
        while (j >= key->n) j -= key->n;
        act = key->acts[j];
        if (act == cur) break;
        if (!ok_now || menu_exit_ok(cfg, key->btn, act)) return act;
        *passed = 1;
    }
    return -1;
}

/* What an action is called on the page (English: the key for its translation). */
static const char* menu_action_en(int act, int stock_none) {
    switch (act) {
    case CPL_ACT_STOCK: return stock_none ? CPL_MSG_ACT_NOTHING : CPL_MSG_ACT_BMW;
    case CPL_ACT_HOME: return CPL_MSG_ACT_HOME;
    case CPL_ACT_BACK: return CPL_MSG_ACT_BACK;
    case CPL_ACT_CIC_HOME: return CPL_MSG_ACT_CIC_HOME;
    case CPL_ACT_MAPS: return CPL_MSG_ACT_MAPS;
    case CPL_ACT_NOW_PLAYING: return CPL_MSG_ACT_NOW_PLAYING;
    case CPL_ACT_PHONE: return CPL_MSG_ACT_PHONE;
    case CPL_ACT_MUSIC: return CPL_MSG_ACT_MUSIC;
    case CPL_ACT_SIRI: return CPL_MSG_ACT_SIRI;
    case CPL_ACT_PLAY_PAUSE: return CPL_MSG_ACT_PLAY_PAUSE;
    case CPL_ACT_CALL: return CPL_MSG_ACT_CALL;
    case CPL_ACT_CALL_ONLY: return CPL_MSG_ACT_CALL_ONLY;
    case CPL_ACT_SKIP: return CPL_MSG_ACT_SKIP;
    case CPL_ACT_KNOB: return CPL_MSG_ACT_KNOB;
    case CPL_ACT_SELECT: return CPL_MSG_ACT_SELECT;
    default: return cpl_action_name(act);   /* set on the stick only: its buttons.txt word */
    }
}

/* ---- maxfps.txt and drive.txt, read as cicplay.c reads them (a number first; else its default) ---- */
static int menu_number(const char* t, int n, int* v) {
    int i = 0, d = 0, x = 0;
    while (i < n && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) ++i;
    while (i < n && t[i] >= '0' && t[i] <= '9' && d < 6) { x = x * 10 + (t[i] - '0'); ++i; ++d; }
    *v = x;
    return d > 0;
}
static int menu_fps_of(const char* t, int n) {
    int v = 0;
    return menu_number(t, n, &v) && v >= 5 && v <= 60 ? v : CPL_FPS;
}
static int menu_drive_of(const char* t, int n) {
    int v = 0;
    return menu_number(t, n, &v) && v == 1 ? 1 : 0;
}
/* The digits of v and a newline; returns the length. */
static int menu_number_text(char* out, int v) {
    char d[8]; int n = 0, k = 0;
    do { int q = 0, r = v; while (r >= 10) { r -= 10; ++q; } d[n++] = (char)('0' + r); v = q; } while (v && n < 7);
    while (n) out[k++] = d[--n];
    out[k++] = '\n';
    return k;
}

/* ---- "Buttons to defaults": the second press within MENU_RESET_MS resets ---- */
struct MenuReset { long armed_ms; int armed; };
/* 1: reset now (and disarmed); 0: armed (or armed again, the first press too long ago). */
static int menu_reset_press(struct MenuReset* r, long now) {
    if (r->armed && (unsigned long)(now - r->armed_ms) <= (unsigned long)MENU_RESET_MS) { r->armed = 0; return 1; }
    r->armed = 1; r->armed_ms = now;
    return 0;
}
static int menu_reset_shown(const struct MenuReset* r, long now) {
    return r->armed && (unsigned long)(now - r->armed_ms) <= (unsigned long)MENU_RESET_MS;
}

/* ---- labels ---- */
/* Appends en, in the page's language, to out at len (at most cap - 1 bytes in all); returns the new length. */
typedef unsigned (*MenuTr)(char* out, unsigned len, unsigned cap, const char* en);
/* What the labels show: the files as they are now, and the words for on and off in the page's language. */
struct MenuState {
    const struct CplButtonConfig* btn;   /* buttons.txt (cpl_buttons_parse; the defaults where it says nothing) */
    int fps, drive, sw[MENU_SW_COUNT], reset_armed;
    int ticks;                           /* 1: checkboxes show their tick (so their text says no on / off) */
    const char* on;
    const char* off;
    int log_debug, log_mb;               /* the log level (1 Debugging) and the limit in MB (cpl_log_cfg.h) */
};
static unsigned menu_put(char* out, unsigned len, unsigned cap, const char* s) {
    while (*s && len + 1 < cap) out[len++] = *s++;
    return len;
}
static unsigned menu_put_num(char* out, unsigned len, unsigned cap, int v) {
    char t[8]; int k = menu_number_text(t, v) - 1, i;
    for (i = 0; i < k && len + 1 < cap; ++i) out[len++] = t[i];
    return len;
}
/* A checkbox's state (its tick): 1 on. 0 for every other item. */
static int menu_ticked(const struct MenuItem* it, const struct MenuState* st) {
    if (it->kind == MK_CALL_LIST) return st->btn->call_list != 0;
    if (it->kind == MK_SWITCH) return st->sw[it->arg] != 0;
    return 0;
}
/* The text of item it (not 0-terminated); for MK_ABOUT and MK_DIAG only "Name: ", the caller adds the value. */
static unsigned menu_label(char* out, unsigned cap, const struct MenuItem* it, const struct MenuState* st, MenuTr tr) {
    unsigned n = 0;
    switch (it->kind) {
    case MK_OPEN:
        n = tr(out, n, cap, it->en);
        if (it->arg == MP_FPS) { n = menu_put(out, n, cap, ": "); n = menu_put_num(out, n, cap, st->fps); n = menu_put(out, n, cap, CPL_MSG_MENU_FPS_UNIT); }
        if (it->arg == MP_DRIVE) { n = menu_put(out, n, cap, ": "); n = tr(out, n, cap, st->drive ? CPL_MSG_DRIVE_RIGHT : CPL_MSG_DRIVE_LEFT); }
        return n;
    case MK_KEY: {
        const struct MenuKey* k = &kMenuKeys[it->arg];
        n = tr(out, n, cap, it->en);
        n = menu_put(out, n, cap, ": ");
        return tr(out, n, cap, menu_action_en(st->btn->action[k->btn], k->stock_none));
    }
    case MK_WHEEL_DIR:
        n = tr(out, n, cap, it->en); n = menu_put(out, n, cap, ": ");
        return tr(out, n, cap, st->btn->mfl_wheel_inverted ? CPL_MSG_MENU_REVERSED : CPL_MSG_MENU_NORMAL);
    case MK_CALL_LIST:
    case MK_SWITCH:   /* checkboxes: the text, and the state only when there is no tick to show it */
        n = tr(out, n, cap, it->en);
        if (st->ticks) return n;
        n = menu_put(out, n, cap, ": ");
        return menu_put(out, n, cap, menu_ticked(it, st) ? st->on : st->off);
    case MK_NAVOUT:
        n = tr(out, n, cap, it->en);
        return st->btn->nav_outside == it->arg ? tr(out, n, cap, CPL_MSG_MENU_CHOSEN) : n;
    case MK_FPS:
        n = menu_put_num(out, n, cap, it->arg); n = menu_put(out, n, cap, CPL_MSG_MENU_FPS_UNIT);
        return st->fps == it->arg ? tr(out, n, cap, CPL_MSG_MENU_CHOSEN) : n;
    case MK_DRIVE:
        n = tr(out, n, cap, it->en);
        return st->drive == it->arg ? tr(out, n, cap, CPL_MSG_MENU_CHOSEN) : n;
    case MK_LOG_LEVEL:
        n = tr(out, n, cap, it->en); n = menu_put(out, n, cap, ": ");
        return tr(out, n, cap, st->log_debug ? CPL_MSG_LOG_DEBUG : CPL_MSG_LOG_INFO);
    case MK_LOG_SIZE:
        n = tr(out, n, cap, it->en); n = menu_put(out, n, cap, ": ");
        return menu_put(out, menu_put_num(out, n, cap, st->log_mb), cap, CPL_MSG_MENU_MB_UNIT);
    case MK_RESET:
        return tr(out, n, cap, st->reset_armed ? CPL_MSG_MENU_RESET_AGAIN : it->en);
    default:   /* MK_ABOUT, MK_DIAG */
        n = tr(out, n, cap, it->en);
        return menu_put(out, n, cap, ": ");
    }
}

/* ---- the line under a page's buttons ---- */
enum MenuNote { MN_PAGE, MN_NOT_SAVED, MN_NEED_EXIT, MN_RESET_DONE, MN_BLANK };
/* MN_PAGE: what the page always says (when its settings apply). */
static const char* menu_note_en(int page, int note) {
    switch (note) {
    case MN_NOT_SAVED: return CPL_MSG_MENU_NOT_SAVED;
    case MN_NEED_EXIT: return CPL_MSG_MENU_NEED_EXIT;
    case MN_RESET_DONE: return CPL_MSG_MENU_RESET_DONE;
    case MN_BLANK: return "";
    default: break;
    }
    if (page == MP_SWITCHES) return CPL_MSG_MENU_NEXT_START;
    if (page == MP_ADVANCED || page == MP_NAVOUT) return "";   /* NAV outside: at once (nav_outside_now) */
    return CPL_MSG_MENU_NEXT_CONNECT;
}

/* ---- About and Diagnostics: the words for what libcicplay says (cpl_paths.h) ---- */
static const char* menu_l1_en(int st) {
    switch (st) {
    case CPL_L1ST_OFF: return CPL_MSG_SET_OFF;
    case CPL_L1ST_READY: return CPL_MSG_DIAG_READY;
    case CPL_L1ST_TAKEN: return CPL_MSG_DIAG_ON_SCREEN;
    case CPL_L1ST_BLOCKED: return CPL_MSG_DIAG_CAMERA;
    case CPL_L1ST_PAUSED: return CPL_MSG_DIAG_PAUSED;
    case CPL_L1ST_GIVEN: return CPL_MSG_DIAG_GIVEN;
    default: return "?";
    }
}
static const char* menu_audio_en(int st) {
    switch (st) {
    case CPL_AUDIO_OFF: return CPL_MSG_DIAG_NOT_STARTED;
    case CPL_AUDIO_DRA300: return CPL_MSG_DIAG_OK;
    case CPL_AUDIO_DRA300_RETRY: return CPL_MSG_DIAG_RETRYING;
    case CPL_AUDIO_DRA300_FAILED: return CPL_MSG_DIAG_FAILED;
    default: return "?";
    }
}
static const char* menu_call_en(int st) {
    return st == CPL_CALL_RINGING ? CPL_MSG_DIAG_RINGING : st == CPL_CALL_ACTIVE ? CPL_MSG_DIAG_ACTIVE : CPL_MSG_DIAG_NONE;
}

#endif
