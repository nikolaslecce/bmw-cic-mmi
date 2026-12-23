#ifndef CPL_PNG_OUT_H
#define CPL_PNG_OUT_H
/* A picture of ours as a PNG file in memory, for HmiMain's bmw::Image (the Performance page's g-force circle): 8-bit RGBA,
 * each row stored as its difference from the row above (filter "Up"), packed with one block of fixed Huffman codes whose
 * only matches are runs of one byte (distance 1). Drawings of flat areas and lines become a few percent of their size.
 *
 * Plain freestanding C for gcc 3.3.5 C++ (SH4) and host tests: no libc, no "/" or "%", 32-bit arithmetic only.
 * Host tests: bmw-cic-mmi-notes/tests/gforce_views_test.c. */

/* Writes row y (4 bytes a pixel: red, green, blue, opacity) to rgba. */
typedef void (*PngRowFn)(const void* ctx, int y, unsigned char* rgba);

struct PngOut {
    unsigned char* b; unsigned cap, n;
    int full;                      /* the buffer is too small: nothing more is written */
    unsigned bits, nbits;          /* bits not yet written, the first one lowest */
    int last; unsigned run;        /* the byte before, and how often it came again since */
    unsigned s1, s2;               /* Adler-32 */
};

static inline void png_byte(struct PngOut* o, unsigned v) {
    if (o->n < o->cap) o->b[o->n++] = (unsigned char)v;
    else o->full = 1;
}
static inline void png_be32(struct PngOut* o, unsigned v) {
    png_byte(o, v >> 24); png_byte(o, v >> 16); png_byte(o, v >> 8); png_byte(o, v);
}
static inline void png_bits(struct PngOut* o, unsigned v, unsigned n) {
    o->bits |= v << o->nbits; o->nbits += n;
    while (o->nbits >= 8) { png_byte(o, o->bits & 255); o->bits >>= 8; o->nbits -= 8; }
}
/* A Huffman code: its first bit is its highest. */
static inline void png_code(struct PngOut* o, unsigned code, unsigned n) {
    unsigned r = 0;
    for (unsigned i = 0; i < n; ++i) r |= (code >> i & 1) << (n - 1 - i);
    png_bits(o, r, n);
}
static inline void png_literal(struct PngOut* o, unsigned v) {
    if (v < 144) png_code(o, 0x30 + v, 8);
    else png_code(o, 0x190 + v - 144, 9);
}
/* The byte before again, len (3..258) times. */
static inline void png_repeat(struct PngOut* o, unsigned len) {
    static const unsigned short kBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83,
                                             99, 115, 131, 163, 195, 227, 258};
    static const unsigned char kExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    int i = 28;
    while (len < kBase[i]) --i;
    if (i < 23) png_code(o, (unsigned)i + 1, 7);           /* symbols 257..279 */
    else png_code(o, 0xc0 + (unsigned)i - 23, 8);          /* 280..285 */
    png_bits(o, len - kBase[i], kExtra[i]);
    png_code(o, 0, 5);                                     /* distance 1 */
}
static inline void png_flush(struct PngOut* o) {
    if (o->run >= 3) png_repeat(o, o->run);
    else while (o->run) { png_literal(o, (unsigned)o->last); --o->run; }
    o->run = 0;
}
static inline void png_put(struct PngOut* o, unsigned v) {
    o->s1 += v; if (o->s1 >= 65521) o->s1 -= 65521;
    o->s2 += o->s1; if (o->s2 >= 65521) o->s2 -= 65521;
    if ((int)v == o->last) {
        if (++o->run == 258) png_flush(o);
        return;
    }
    png_flush(o);
    png_literal(o, v);
    o->last = (int)v;
}
/* A chunk's length goes in front of it once it is known, and its CRC behind it. from: where its length is. */
static inline unsigned png_chunk(struct PngOut* o, const char* name) {
    unsigned from = o->n;
    png_be32(o, 0);
    for (int i = 0; i < 4; ++i) png_byte(o, (unsigned char)name[i]);
    return from;
}
static inline void png_chunk_end(struct PngOut* o, unsigned from) {
    static const unsigned kCrc[16] = {0x00000000u, 0x1db71064u, 0x3b6e20c8u, 0x26d930acu, 0x76dc4190u, 0x6b6b51f4u,
                                      0x4db26158u, 0x5005713cu, 0xedb88320u, 0xf00f9344u, 0xd6d6a3e8u, 0xcb61b38cu,
                                      0x9b64c2b0u, 0x86d3d2d4u, 0xa00ae278u, 0xbdbdf21cu};
    if (o->full) return;
    unsigned len = o->n - from - 8, c = ~0u;
    for (unsigned i = from + 4; i < o->n; ++i) {
        c = kCrc[(c ^ o->b[i]) & 15] ^ c >> 4;
        c = kCrc[(c ^ (unsigned)o->b[i] >> 4) & 15] ^ c >> 4;
    }
    for (int k = 0; k < 4; ++k) o->b[from + (unsigned)k] = (unsigned char)(len >> (24 - 8 * k));
    png_be32(o, ~c);
}
/* The picture in out: its length, 0 when cap is too small. work: 2 * 4 * w bytes. */
static inline unsigned png_rgba(unsigned char* out, unsigned cap, int w, int h, PngRowFn row, const void* ctx,
                                unsigned char* work) {
    static const unsigned char kSign[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    struct PngOut o = {out, cap, 0, 0, 0, 0, -1, 0, 1, 0};
    unsigned char *now = work, *above = work + 4 * w;
    unsigned c;
    int i, y;
    for (i = 0; i < 8; ++i) png_byte(&o, kSign[i]);
    c = png_chunk(&o, "IHDR");
    png_be32(&o, (unsigned)w); png_be32(&o, (unsigned)h);
    png_byte(&o, 8); png_byte(&o, 6);                      /* 8 bits, RGBA */
    png_byte(&o, 0); png_byte(&o, 0); png_byte(&o, 0);
    png_chunk_end(&o, c);
    c = png_chunk(&o, "IDAT");
    png_byte(&o, 0x78); png_byte(&o, 0x01);
    png_bits(&o, 3, 3);                                    /* the last block, fixed codes */
    for (i = 0; i < 4 * w; ++i) above[i] = 0;
    for (y = 0; y < h && !o.full; ++y) {
        unsigned char* t;
        row(ctx, y, now);
        png_put(&o, 2);
        for (i = 0; i < 4 * w; ++i) png_put(&o, (unsigned char)(now[i] - above[i]));
        t = above; above = now; now = t;
    }
    png_flush(&o);
    png_code(&o, 0, 7);
    if (o.nbits) png_bits(&o, 0, 8 - o.nbits);
    png_be32(&o, o.s2 << 16 | o.s1);
    png_chunk_end(&o, c);
    c = png_chunk(&o, "IEND");
    png_chunk_end(&o, c);
    return o.full ? 0 : o.n;
}

#endif
