/* The Apple CarPlay page's connect bar: how far a connect has come, from the status texts libcicplay shows (English,
 * before translation). It fills in even steps and is empty when all is good: CarPlay running with its picture not
 * being started, a stop, or the end of a session that was good. A connect that fails before it was ever good holds at
 * the step it reached until the next one starts. Pure (no libc): included by cpl_hmi.cpp and the host test. */
#ifndef CPL_CONN_BAR_H
#define CPL_CONN_BAR_H

#include "cpl_messages.h"

/* The steps, in the order a wireless connect takes them; a cable connect leaves out CB_BT..CB_ASK. */
enum { CB_NONE, CB_WAIT, CB_BT, CB_WIFI, CB_LOOK, CB_ASK, CB_CONN, CB_VERIFIED, CB_SETUP, CB_PREP, CB_AUDIO,
       CB_PICTURE, CB_CIC, CB_STEPS };

typedef struct conn_bar {
    int step;   /* CB_*: the step reached, CB_NONE when empty */
    int wl;     /* the wireless scale: a wireless text came in this connect or the one before */
    int good;   /* it was good (empty for that) since the connect started */
} conn_bar;

static void conn_bar_reset(conn_bar* b) { b->step = CB_NONE; b->wl = 0; b->good = 0; }

static int cb_eq(const char* a, const char* b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

/* The fill in % of a step: cable 10 slots, wireless 14 (step / slots, rounded), so the last step is never full. */
static int cb_fill(int step, int wl) {
    static const unsigned char kCable[CB_STEPS] = {0, 10, 0, 0, 0, 0, 20, 30, 40, 60, 70, 80, 90};
    static const unsigned char kWireless[CB_STEPS] = {0, 7, 14, 21, 29, 36, 43, 50, 57, 71, 79, 86, 93};
    if (step <= CB_NONE || step >= CB_STEPS) return 0;
    return wl ? kWireless[step] : kCable[step];
}

/* The step a text of the CarPlay core names, or CB_NONE. */
static int cb_core_step(const char* cp, int* wl) {
    if (cb_eq(cp, CPL_MSG_CONNECT_USB) || cb_eq(cp, CPL_MSG_USB_RESTARTING)) { *wl = 0; return CB_WAIT; }
    if (cb_eq(cp, CPL_MSG_WL_STARTING) || cb_eq(cp, CPL_MSG_WL_WAITING)) { *wl = 1; return CB_WAIT; }
    if (cb_eq(cp, CPL_MSG_CONNECT_AUTO) || cb_eq(cp, CPL_MSG_STATE_WAITING)) return CB_WAIT;
    if (cb_eq(cp, CPL_MSG_WL_BT_CONNECTED)) { *wl = 1; return CB_BT; }
    if (cb_eq(cp, CPL_MSG_WL_JOINED)) { *wl = 1; return CB_WIFI; }
    if (cb_eq(cp, CPL_MSG_WL_HAS_ADDRESS)) { *wl = 1; return CB_LOOK; }
    if (cb_eq(cp, CPL_MSG_WL_ASKING)) { *wl = 1; return CB_ASK; }
    if (cb_eq(cp, CPL_MSG_STATE_CONNECTED)) return CB_CONN;
    if (cb_eq(cp, CPL_MSG_STATE_VERIFIED)) return CB_VERIFIED;
    if (cb_eq(cp, CPL_MSG_STATE_SETTING_UP)) return CB_SETUP;
    return CB_NONE;
}

/* The step auto-open's player names while it starts the picture, or CB_NONE. */
static int cb_player_step(const char* player) {
    if (cb_eq(player, CPL_MSG_PLAYER_PREPARING)) return CB_PREP;
    if (cb_eq(player, CPL_MSG_PLAYER_AUDIO)) return CB_AUDIO;
    if (cb_eq(player, CPL_MSG_PLAYER_PICTURE)) return CB_PICTURE;
    if (cb_eq(player, CPL_MSG_PLAYER_WAIT)) return CB_CIC;
    return CB_NONE;
}

/* The player is not starting and has not failed: playing, stopped by another source, or not there. */
static int cb_player_quiet(const char* player) {
    return !player[0] || cb_eq(player, CPL_MSG_PLAYER_STARTED) || cb_eq(player, CPL_MSG_PLAYER_STOPPED) ||
           cb_eq(player, CPL_MSG_PLAYER_STOPPING);
}

/* The bar's fill (0..100) for the core's status text cp and the player's text (either may be ""). */
static int conn_bar_fill(conn_bar* b, const char* cp, const char* player) {
    int s;
    if (!cp) cp = "";
    if (!player) player = "";
    s = cb_core_step(cp, &b->wl);
    if (s != CB_NONE) {
        b->step = s;
        b->good = 0;
    } else if (cb_eq(cp, CPL_MSG_STATE_RUNNING)) {
        s = cb_player_step(player);
        if (s != CB_NONE) { b->step = s; b->good = 0; }
        else if (cb_player_quiet(player)) { b->step = CB_NONE; b->good = 1; }
        /* else the picture failed: hold */
    } else if (cb_eq(cp, CPL_MSG_CLOSING) || cb_eq(cp, CPL_MSG_RESULT_STOPPED)) {
        b->step = CB_NONE;   /* stopped on purpose */
        b->good = 0;
    } else if (b->good) {
        b->step = CB_NONE;   /* the end of a good session, or a note about it */
    }
    /* else a connect that failed before it was good: hold */
    return cb_fill(b->step, b->wl);
}

#endif /* CPL_CONN_BAR_H */
