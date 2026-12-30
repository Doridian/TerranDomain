/* The compression of the game's archives (docs/FORMATS.md, "Compression"):
 * PKWARE Data Compression Library streams, binary mode, read and written.
 *
 * Our own implementation, built by tools/ssa.py and into the port (port/platform/Compression.cpp). The format has many valid
 * encodings of the same data; dcl_implode makes the choices the library in
 * Low-Level Engine.dll makes (lle:10082a30), so that what it writes is the
 * archives' own bytes: which earlier copy it takes, when it prefers a
 * literal, and what it sees in its window beyond the end of the data.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
    BLOCK = 0x1000,     /* read at a time */
    MAX_MATCH = 0x204,  /* the longest copy, and the lookahead kept after a block */
    WINDOW = 2 * BLOCK + MAX_MATCH,
    PAIRS = 0x900,      /* values of pair() */
    LENGTHS = 16,
    DISTANCES = 64,
    END_CODE = 519      /* the length that means the end */
};

/* code lengths, from which the canonical codes follow; and each length
 * symbol's extra bits and base */
static const uint8_t LENGTH_BITS[LENGTHS] = {2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7};
static const uint8_t LENGTH_EXTRA[LENGTHS] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8};
static const uint16_t LENGTH_BASE[LENGTHS] = {3, 2, 4, 5, 6, 7, 8, 9, 10, 12, 16, 24, 40, 72, 136, 264};

static int distance_bits(int symbol)
{
    return symbol == 0 ? 2 : symbol < 3 ? 4 : symbol < 7 ? 5 : symbol < 22 ? 6 : symbol < 48 ? 7 : 8;
}

/* The codes: canonical, first symbol highest, sent from the top bit down;
 * kept here reversed, for a stream that fills bytes from the low bit. */
typedef struct {
    uint8_t length_bits[LENGTHS], distance_bits[DISTANCES];
    uint8_t length_code[LENGTHS], distance_code[DISTANCES];
    uint8_t length_symbol[256], distance_symbol[256]; /* by the next 8 bits */
} Codes;

static void make_codes(const uint8_t *bits, int n, uint8_t *code, uint8_t *symbol)
{
    unsigned next = 256; /* in units of 1/256 of the code space, from the top */
    for (int len = 1; len <= 8; len++)
        for (int s = 0; s < n; s++) {
            if (bits[s] != len)
                continue;
            next -= 256u >> len;
            unsigned c = 0;
            for (int b = 0; b < 8; b++)
                if (next & (0x80u >> b))
                    c |= 1u << b;
            code[s] = (uint8_t)c;
            for (unsigned rest = 0; rest < 256; rest += 1u << len)
                symbol[c | rest] = (uint8_t)s;
        }
}

static void init_codes(Codes *c)
{
    memcpy(c->length_bits, LENGTH_BITS, LENGTHS);
    for (int s = 0; s < DISTANCES; s++)
        c->distance_bits[s] = (uint8_t)distance_bits(s);
    make_codes(c->length_bits, LENGTHS, c->length_code, c->length_symbol);
    make_codes(c->distance_bits, DISTANCES, c->distance_code, c->distance_symbol);
}

/* --- reading --- */

typedef struct {
    const uint8_t *in;
    size_t size, pos;
    uint32_t bits;
    int count, bad;
} BitReader;

static unsigned peek8(BitReader *r)
{
    while (r->count < 8) {
        /* bytes past the end read as 0: a last code may be looked up with them */
        r->bits |= (uint32_t)(r->pos < r->size ? r->in[r->pos] : 0) << r->count;
        r->pos++;
        r->count += 8;
    }
    return r->bits & 0xff;
}

static unsigned take(BitReader *r, int n)
{
    if (n == 0)
        return 0;
    peek8(r);
    unsigned v = r->bits & ((1u << n) - 1);
    r->bits >>= n;
    r->count -= n;
    if (r->pos - (size_t)(r->count / 8) > r->size)
        r->bad = 1;
    return v;
}

/* Decompress in[0..in_size) to at most out_max bytes; *out_size is how many there
 * were. Returns the bytes of the input used, or 0 when the stream is wrong or
 * doesn't fit: *out_size is then more than out_max if that was why. */
size_t dcl_explode_up_to(const uint8_t *in, size_t in_size, uint8_t *out, size_t out_max, size_t *out_size)
{
    Codes codes;
    BitReader r = {in, in_size, 2, 0, 0, 0};
    size_t n = 0;
    *out_size = 0;
    if (in_size < 4 || in[0] != 0 || in[1] < 4 || in[1] > 6)
        return 0;
    init_codes(&codes);
    for (;;) {
        if (!take(&r, 1)) {
            unsigned c = take(&r, 8);
            if (r.bad)
                return 0;
            if (n >= out_max) {
                *out_size = n + 1;
                return 0;
            }
            out[n++] = (uint8_t)c;
            continue;
        }
        int s = codes.length_symbol[peek8(&r)];
        take(&r, codes.length_bits[s]);
        unsigned length = LENGTH_BASE[s] + take(&r, LENGTH_EXTRA[s]);
        if (r.bad)
            return 0;
        if (length == END_CODE) {
            *out_size = n;
            return r.pos - (size_t)(r.count / 8);
        }
        int low = length == 2 ? 2 : in[1];
        s = codes.distance_symbol[peek8(&r)];
        take(&r, codes.distance_bits[s]);
        size_t distance = ((size_t)s << low) + take(&r, low) + 1;
        if (r.bad)
            return 0;
        if (length > out_max - n) {
            *out_size = n + length;
            return 0;
        }
        for (; length; length--, n++)
            out[n] = distance > n ? 0 : out[n - distance];      /* PKWARE's window starts as zeros */
    }
}

/* The same for data whose size is known: 0 if it's another. */
size_t dcl_explode(const uint8_t *in, size_t in_size, uint8_t *out, size_t out_size)
{
    size_t found;
    size_t used = dcl_explode_up_to(in, in_size, out, out_size, &found);
    return found == out_size ? used : 0;
}

/* --- writing --- */

typedef struct {
    Codes codes;
    int window_bits;          /* 4, 5 or 6: windows of 1024, 2048 or 4096 bytes */
    uint8_t *out;
    size_t out_max, out_pos;  /* out_pos counts on past out_max */
    uint32_t bits;
    int bit_count;
    unsigned distance;        /* of the last match found, less one */
    int16_t border[MAX_MATCH + 2];
    uint16_t first[PAIRS];    /* pair value -> its first place in the positions */
    /* The data in the window, then the positions of every pair of bytes in
     * it, ordered by pair() and then by position, as little-endian u16s.
     * One array, because a comparison near the end of the last block can run
     * on from the data into the positions, and what it finds there counts. */
    uint8_t mem[WINDOW + 2 * WINDOW];
} Writer;

static void put(Writer *w, unsigned value, int n)
{
    w->bits |= (uint32_t)value << w->bit_count;
    w->bit_count += n;
    while (w->bit_count >= 8) {
        if (w->out_pos < w->out_max)
            w->out[w->out_pos] = (uint8_t)w->bits;
        w->out_pos++;
        w->bits >>= 8;
        w->bit_count -= 8;
    }
}

static void put_length(Writer *w, unsigned length)
{
    int s = LENGTHS - 1;
    if (length == 2)
        s = 1;
    else if (length == 3)
        s = 0;
    else
        while (LENGTH_BASE[s] > length)
            s--;
    put(w, 1, 1);
    put(w, w->codes.length_code[s], w->codes.length_bits[s]);
    put(w, length - LENGTH_BASE[s], LENGTH_EXTRA[s]);
}

static void put_match(Writer *w, unsigned length)
{
    int low = length == 2 ? 2 : w->window_bits;
    put_length(w, length);
    unsigned s = w->distance >> low;
    put(w, w->codes.distance_code[s], w->codes.distance_bits[s]);
    put(w, w->distance & ((1u << low) - 1), low);
}

static unsigned pair(const uint8_t *p)
{
    return p[0] * 4u + p[1] * 5u;
}

static unsigned position(const Writer *w, unsigned i)
{
    const uint8_t *p = w->mem + WINDOW + 2 * i;
    return p[0] | (unsigned)p[1] << 8;
}

/* Index the pairs that start in [begin, end). */
static void index_pairs(Writer *w, unsigned begin, unsigned end)
{
    unsigned sum = 0;
    memset(w->first, 0, sizeof w->first);
    for (unsigned p = begin; p < end; p++)
        w->first[pair(w->mem + p)]++;
    for (int i = 0; i < PAIRS; i++)
        w->first[i] = (uint16_t)(sum += w->first[i]);
    for (unsigned p = end; p-- > begin;) {
        unsigned i = --w->first[pair(w->mem + p)];
        w->mem[WINDOW + 2 * i] = (uint8_t)p;
        w->mem[WINDOW + 2 * i + 1] = (uint8_t)(p >> 8);
    }
}

/* Extend the table of borders (Knuth-Morris-Pratt) of the text at s to n. */
static void extend_borders(Writer *w, const uint8_t *s, int *k, int *b, int n)
{
    while (*k < n) {
        if (s[*k] != s[*b]) {
            *b = w->border[*b];
            if (*b != -1)
                continue;
        }
        w->border[++*k] = (int16_t)++*b;
    }
}

/* The longest earlier copy of what is at `at`, 0 if none; the nearest one of
 * those as long. Sets w->distance. */
static unsigned find_match(Writer *w, unsigned at, unsigned window)
{
    const uint8_t *mem = w->mem, *s = mem + at;
    uint16_t *first = &w->first[pair(s)];
    unsigned i = *first, oldest = at - window + 1;
    int best = 1, n;

    if (position(w, i) < oldest) {
        while (position(w, i) < oldest)
            i++;
        *first = (uint16_t)i;
    }
    /* at itself is among the positions, so the walk ends inside its pair's */
    for (;; i++) {
        const uint8_t *p = mem + position(w, i);
        if (p + 1 >= s)
            return best >= 2 ? (unsigned)best : 0;
        if (p[best - 1] != s[best - 1] || p[0] != s[0])
            continue;
        for (n = 2; n < MAX_MATCH && p[n] == s[n]; n++)
            ;
        if (n < best)
            continue;
        w->distance = (unsigned)(s - p) - 1;
        best = n;
        if (n > 10)
            break;
    }
    if (best == MAX_MATCH || mem + position(w, i + 1) + 1 >= s)
        return (unsigned)best;

    /* a long one: go on with its borders, comparing no byte twice */
    int k = 1, b = 0;
    w->border[0] = -1;
    w->border[1] = 0;
    extend_borders(w, s, &k, &b, best);
    const uint8_t *p, *end = mem + position(w, i) + best; /* compared so far */
    n = best;
    for (;;) {
        n = w->border[n];
        if (n == -1)
            n = 0;
        do {
            p = mem + position(w, ++i);
            if (p + 1 >= s)
                return (unsigned)best;
        } while (p + n < end);
        if (p[best - 2] != s[best - 2]) {
            do {
                p = mem + position(w, ++i);
                if (p + 1 >= s)
                    return (unsigned)best;
            } while (p[best - 2] != s[best - 2] || p[0] != s[0]);
            n = 2;
            end = p + 2;
        } else if (p + n != end) {
            n = 0;
            end = p;
        }
        while (n < MAX_MATCH && *end == s[n]) {
            if (++n < MAX_MATCH)
                end++;
        }
        if (n < best)
            continue;
        w->distance = (unsigned)(s - p) - 1;
        if (n == best)
            continue;
        best = n;
        if (n == MAX_MATCH)
            return (unsigned)best;
        extend_borders(w, s, &k, &b, best);
    }
}

/* The length to copy at `at`, or 0 for a literal. `last`: no more data after end. */
static unsigned choose(Writer *w, unsigned at, unsigned end, int last, unsigned window)
{
    unsigned length = find_match(w, at, window);
    while (length != 0) {
        if (length == 2 && w->distance >= 0x100)
            return 0;
        if (last && at + length > end) {
            length = end - at;
            return length < 2 || (length == 2 && w->distance >= 0x100) ? 0 : length;
        }
        if (length >= 8 || at + 1 >= end)
            return length;
        /* a longer copy one byte on is worth a literal first */
        unsigned distance = w->distance;
        unsigned next = find_match(w, at + 1, window);
        if (next > length && (next > length + 1 || distance > 0x80))
            return 0;
        w->distance = distance;
        return length;
    }
    return 0;
}

/* Compress in[0..in_size) with a window of 1024, 2048 or 4096 bytes. Returns
 * the stream's size, which may exceed out_max (then out holds only its
 * start), or 0 for a wrong window or no memory. */
size_t dcl_implode(const uint8_t *in, size_t in_size, unsigned window, uint8_t *out, size_t out_max)
{
    Writer *w;
    size_t in_pos = 0, size;
    unsigned at = window + MAX_MATCH;
    int round = 0, last = 0;
    if (window != 1024 && window != 2048 && window != 4096)
        return 0;
    w = calloc(1, sizeof *w);
    if (w == NULL)
        return 0;
    init_codes(&w->codes);
    w->window_bits = window == 1024 ? 4 : window == 2048 ? 5 : 6;
    w->out = out;
    w->out_max = out_max;
    put(w, 0, 8); /* binary: literals as they are */
    put(w, (unsigned)w->window_bits, 8);

    while (!last && in_size != 0) {
        unsigned got = in_size - in_pos < BLOCK ? (unsigned)(in_size - in_pos) : BLOCK;
        memcpy(w->mem + window + MAX_MATCH, in + in_pos, got);
        in_pos += got;
        last = got < BLOCK;
        unsigned end = window + got + (last ? MAX_MATCH : 0);

        /* from what the window holds: nothing yet, all but its first
         * MAX_MATCH bytes (4096 only), all of it */
        index_pairs(w, round == 0 ? at : round == 1 ? at - window + MAX_MATCH : at - window, end + 1);
        round += round == 0 && window != 4096 ? 2 : 1;

        while (at < end) {
            unsigned length = choose(w, at, end, last, window);
            if (length != 0) {
                put_match(w, length);
                at += length;
            } else {
                put(w, 0, 1);
                put(w, w->mem[at++], 8);
            }
        }
        if (!last) {
            at -= BLOCK;
            memmove(w->mem, w->mem + BLOCK, window + MAX_MATCH);
        }
    }
    put_length(w, END_CODE);
    if (w->bit_count)
        put(w, 0, 8 - w->bit_count);
    size = w->out_pos;
    free(w);
    return size;
}
