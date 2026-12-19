#ifndef CPL_ONLINE_DATA_H
#define CPL_ONLINE_DATA_H
/* The "Online services" page's lines (CPPlugin.xml state 510) and the log's byte dumps. No HmiMain calls in here
 * (the reading and the send are cpl_hmi.cpp's: online services).
 *
 * Values (OnlineValues.v): the int at +124 of each signal, as HmiMain's own getter reads CProvisioningState. What the
 * numbers mean is not known yet: the page shows them as they are, and the log has the signals' bytes.
 *   ONL_PROV   CPxyDUMM::CProvisioningState
 *   ONL_DATA   CPxyDataComIP::CDataConnectionStatus
 *   ONL_NET    CPxyDataComIP::CCurrentNetworkStatus
 *   ONL_AVAIL  CPxyDataComIP::CNetAvailabilityStatus
 * A missing value is "--".
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%" (SH4 libgcc sfuncs bind to
 * HmiMain's PLT). */

enum { ONL_PROV, ONL_DATA, ONL_NET, ONL_AVAIL, ONL_N };
/* What the last "Update services" did: none yet; sent (HmiMain's send returned true); HmiMain's send returned false;
 * not possible (not this HmiMain, its code differs, or the proxy or signal is not there). */
enum { ONL_SEND_NONE, ONL_SEND_SENT, ONL_SEND_REFUSED, ONL_SEND_IMPOSSIBLE };
enum { ONL_LINES = 4 };
typedef struct { unsigned char have[ONL_N]; long v[ONL_N]; unsigned char send, before_have; long before; } OnlineValues;

struct OnlOut { char* p; unsigned n, cap; };
static inline void onl_put(struct OnlOut* o, const char* s) {
    while (*s) { if (o->n + 1 < o->cap) o->p[o->n++] = *s; ++s; }
}
static inline void onl_putc(struct OnlOut* o, char c) { if (o->n + 1 < o->cap) o->p[o->n++] = c; }
static inline void onl_num(struct OnlOut* o, long v) {
    char t[12]; int n = 0;
    unsigned long u = v < 0 ? 0UL - (unsigned long)v : (unsigned long)v;
    do {
        unsigned long q = 0, r = u;                      /* u / 10 by subtraction of 10 * 2^k */
        for (int k = 28; k >= 0; --k) if (r >= (10UL << k)) { r -= 10UL << k; q |= 1UL << k; }
        t[n++] = (char)('0' + r);
        u = q;
    } while (u);
    if (v < 0) onl_putc(o, '-');
    while (n) onl_putc(o, t[--n]);
}
static inline void onl_val(struct OnlOut* o, const OnlineValues* v, int r) {
    if (v->have[r]) onl_num(o, v->v[r]); else onl_put(o, "--");
}
/* Line 0..3 into out (cap bytes with the NUL); returns its length. Another line is "". */
static inline unsigned online_line(char* out, unsigned cap, int line, const OnlineValues* v) {
    struct OnlOut o = {out, 0, cap};
    if (!cap) return 0;
    switch (line) {
    case 0: onl_put(&o, "Provisioning state: "); onl_val(&o, v, ONL_PROV); break;
    case 1: onl_put(&o, "Data connection: "); onl_val(&o, v, ONL_DATA); break;
    case 2: onl_put(&o, "Network: "); onl_val(&o, v, ONL_NET); onl_put(&o, ", available: "); onl_val(&o, v, ONL_AVAIL); break;
    case 3:
        onl_put(&o, "Update services: ");
        if (v->send == ONL_SEND_SENT) {
            onl_put(&o, "sent (state was ");
            if (v->before_have) onl_num(&o, v->before); else onl_put(&o, "--");
            onl_putc(&o, ')');
        } else if (v->send == ONL_SEND_REFUSED) onl_put(&o, "HmiMain did not send it");
        else if (v->send == ONL_SEND_IMPOSSIBLE) onl_put(&o, "not possible here");
        else onl_put(&o, "not sent");
        break;
    default: break;
    }
    out[o.n] = 0;
    return o.n;
}
/* n bytes as "hh hh .. |text|" (text: printable ASCII, '.' otherwise), into out (cap with the NUL); returns its length. */
static inline unsigned online_bytes(char* out, unsigned cap, const unsigned char* p, unsigned n) {
    static const char hex[] = "0123456789abcdef";
    struct OnlOut o = {out, 0, cap};
    if (!cap) return 0;
    for (unsigned i = 0; i < n; ++i) {
        onl_putc(&o, hex[p[i] >> 4]); onl_putc(&o, hex[p[i] & 15]); onl_putc(&o, ' ');
    }
    onl_putc(&o, '|');
    for (unsigned i = 0; i < n; ++i) onl_putc(&o, p[i] >= 0x20 && p[i] < 0x7f ? (char)p[i] : '.');
    onl_putc(&o, '|');
    out[o.n] = 0;
    return o.n;
}
#endif
