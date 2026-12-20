/* cpl_meta_text.h: tidying the phone's now-playing text (UTF-16) before it is a line of the entertainment page.
 *
 * Apps send titles with line breaks, tabs, runs of spaces, a leading BOM or stray control bytes; HmiMain draws a
 * control character as a box and a line break cuts the line. Here every control character, tab, line break, NBSP
 * and U+2028/2029 is a space, a BOM / zero-width character is dropped, runs of spaces become one, and the text is
 * trimmed at both ends. A text of only spaces becomes empty (the page then hides its line).
 *
 * Pure, freestanding C (no libc): used by the plugin and by the host test (bmw-cic-mmi-notes/tests/meta_text_test.c). */
#ifndef CPL_META_TEXT_H
#define CPL_META_TEXT_H

/* 1 = shown as a space, 2 = dropped, 0 = kept. */
static inline int cpl_meta_text_kind(unsigned short c) {
    if (c < 0x20 || c == 0x20 || c == 0x7f || c == 0xa0 || c == 0x2028 || c == 0x2029) return 1;
    if ((c >= 0x80 && c < 0xa0) || c == 0x200b || c == 0x200c || c == 0x200d || c == 0xfeff) return c < 0xa0 ? 1 : 2;
    return 0;
}

/* Tidies u[0..n) in place, NUL-terminates it, returns the new length (<= n). */
static inline unsigned cpl_meta_tidy16(unsigned short* u, unsigned n) {
    unsigned o = 0, i;
    int space = 0;
    if (!u) return 0;
    for (i = 0; i < n; ++i) {
        int k = cpl_meta_text_kind(u[i]);
        if (k == 2) continue;
        if (k == 1) { space = o > 0; continue; }
        if (space) { u[o++] = ' '; space = 0; }
        u[o++] = u[i];
    }
    u[o] = 0;
    return o;
}

#endif
