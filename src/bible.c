#include "bible.h"
#include "strings.h"

typedef struct { u32 at; u16 first; } __attribute__((packed, aligned(2))) chap_t;

extern const u8 lex_bin[], verses_bin[], words_bin[], post_bin[];
extern const chap_t chap_bin[];

const char *const book_name[BOOKS] = BOOK_NAMES;
static const u8 chapters_of[BOOKS] = BOOK_CHAPTERS;
static u16 book_start[BOOKS + 1];
static u8 found[(VERSES + 8) / 8], one[(VERSES + 8) / 8];

void bible_init(void)
{
    u16 n = 0;
    for (u16 b = 0; b < BOOKS; b++) { book_start[b] = n; n += chapters_of[b]; }
    book_start[BOOKS] = n;
}

u16 bible_chapters(u16 book) { return chapters_of[book]; }
u16 bible_first(u16 book, u16 chapter) { return chap_bin[book_start[book] + chapter].first; }

u16 bible_verses(u16 book, u16 chapter)
{
    const chap_t *c = chap_bin + book_start[book] + chapter;
    return c[1].first - c->first;
}

static u16 chapter_of(u16 id)
{
    u16 a = 0, b = CHAPTERS;                    /* a <= answer < b */
    while (b - a > 1) {
        const u16 m = (a + b) >> 1;
        if (chap_bin[m].first <= id) a = m; else b = m;
    }
    return a;
}

ref_t bible_ref(u16 id)
{
    const u16 c = chapter_of(id);
    ref_t r;
    for (r.book = 0; book_start[r.book + 1] <= c; r.book++);
    r.chapter = c - book_start[r.book];
    r.verse = id - chap_bin[c].first;
    return r;
}

char *bible_ref_text(char *out, ref_t r)
{
    strcpy(out, book_name[r.book]);
    out += strlen(out);
    *out++ = ' ';
    out += uintToStr(r.chapter + 1, out, 1);
    *out++ = ':';
    return out + uintToStr(r.verse + 1, out, 1);
}

static const u8 *string(const u8 *table, u16 bases, u16 n)
{
    return table + ((const u32 *)table)[n >> 8] + ((const u16 *)(table + bases * 4))[n];
}

u16 bible_text(u16 id, char *out)
{
    static u16 near_id = 0xFFFF;                /* reading in order does not walk the chapter again */
    static const u8 *near;
    const u8 *p;
    char *o = out;
    bool glue = TRUE;
    u16 v, n;

    const u16 c = chapter_of(id);
    if (near_id <= id && near_id >= chap_bin[c].first) { p = near; v = near_id; }
    else { p = verses_bin + chap_bin[c].at; v = chap_bin[c].first; }
    for (;; v++) {
        n = *p++;
        if (n == 255) { n = p[0] << 8 | p[1]; p += 2; }
        if (v == id) break;
        p += n;
    }
    near = n < 255 ? p - 1 : p - 3;
    near_id = id;
    for (const u8 *end = p + n; p < end; ) {
        u16 t = *p++;
        if (t >= LEX_SINGLE) t = LEX_SINGLE + ((t - LEX_SINGLE) << 8) + *p++;
        const u8 *s = string(lex_bin, LEX_BASES, t);
        const u8 f = *s++;
        if (!glue && !(f & 0x40)) *o++ = ' ';
        for (u16 k = f & 63; k; k--) *o++ = *s++;
        glue = f & 0x80;
    }
    *o = 0;
    return o - out;
}

/* ---- search ---- */

char plain(char ch)
{
    static const char high[65] = "AAAAAA\0CEEEEIIII\0NOOOOO\0\0UUUU\0\0\0AAAAAA\0CEEEEIIII\0NOOOOO\0\0UUUU\0\0\0";
    const u8 c = ch;
    if (c >= 'a' && c <= 'z') return c - 32;
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return c;
    return c >= 0xC0 ? high[c - 0xC0] : 0;
}

/* -1, 0 (the word starts with the prefix) or 1 */
static s16 compare(u16 word, const char *prefix)
{
    const char *w = (const char *)string(words_bin, WORD_BASES, word);
    while (*prefix) {
        if (*w != *prefix) return *w < *prefix ? -1 : 1;
        w++; prefix++;
    }
    return 0;
}

static u16 bound(const char *prefix, s16 limit)         /* first word with compare() > limit */
{
    u16 a = 0, b = WORD_COUNT;
    while (a < b) {
        const u16 m = (a + b) >> 1;
        if (compare(m, prefix) > limit) b = m; else a = m + 1;
    }
    return a;
}

u16 word_find(const char *prefix, u16 *count)
{
    const u16 a = bound(prefix, -1);
    *count = bound(prefix, 0) - a;
    return a;
}

void word_get(u16 word, char *out) { strcpy(out, (const char *)string(words_bin, WORD_BASES, word)); }

static const u8 *posts(u16 word) { return post_bin + ((const u32 *)post_bin)[word]; }

u16 word_uses(u16 word)
{
    const u8 *p = posts(word);
    return p[0] << 8 | p[1];
}

static void add(u16 word)
{
    const u8 *p = posts(word);
    u16 v = 0xFFFF, n = p[0] << 8 | p[1];
    p += 2;
    while (n--) {
        u16 d = *p++;
        if (d & 0x80) d = (d & 0x7F) << 8 | *p++;
        v += d + 1;
        one[v >> 3] |= 0x80 >> (v & 7);
    }
}

/* a word that exists is taken whole; otherwise it stands for every word that starts like it */
u16 search_run(const char *q)
{
    char w[WORD_MAX + 2];
    bool any = FALSE;
    u16 total = 0;

    memset(found, 0xFF, sizeof found);
    while (*q) {
        u16 n = 0, count;
        while (*q == ' ') q++;
        while (*q && *q != ' ') { if (n < WORD_MAX) w[n++] = *q; q++; }
        if (!n) break;
        w[n] = 0;
        memset(one, 0, sizeof one);
        const u16 a = word_find(w, &count);
        if (count && ((const char *)string(words_bin, WORD_BASES, a))[n] == 0) count = 1;
        for (u16 i = 0; i < count; i++) add(a + i);
        for (u16 i = 0; i < sizeof found; i++) found[i] &= one[i];
        any = TRUE;
    }
    if (!any) memset(found, 0, sizeof found);
    for (u16 i = 0; i < sizeof found; i++)
        for (u8 b = found[i]; b; b &= b - 1) total++;
    return total;
}

u16 search_next(u16 from)
{
    while (from < VERSES) {
        if (!(from & 7) && !found[from >> 3]) { from += 8; continue; }
        if (found[from >> 3] & (0x80 >> (from & 7))) return from;
        from++;
    }
    return 0xFFFF;
}

u16 search_prev(u16 from)
{
    while (from) {
        from--;
        if ((from & 7) == 7 && !found[from >> 3]) { from -= 7; continue; }
        if (found[from >> 3] & (0x80 >> (from & 7))) return from;
    }
    return 0xFFFF;
}
