/* The Bible for Mega Drive / Genesis: screens and controls */
#include "config.h"
#include "gfx.h"
#include "bible.h"
#include "save.h"
#include "strings.h"

typedef enum { HOME, BOOKLIST, CHAPTERLIST, READ, SEARCH, RESULTS, BOOKMARKS, ABOUT } screen_t;

#define DIRS (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT)

static u16 at_book, at_chapter, at_verse;               /* what is being read */
static screen_t back_to = CHAPTERLIST;                  /* where B goes from the reading screen */
static char text[VERSE_MAX], small[48];

/* ---- controls ---- */

/* buttons pressed since the last keys(): kept by the vertical interrupt, so a quick press while a page is drawn is not lost */
static vu16 pressed;

static void pad_event(u16 joy, u16 changed, u16 state)
{
    if (joy == JOY_1) pressed |= changed & state;
}

/* wait one frame and return the buttons just pressed; held directions repeat */
static u16 keys(void)
{
    static u16 wait;
    u16 now, hit;

    gfx_wait();
    SYS_disableInts();
    hit = pressed;
    pressed = 0;
    SYS_enableInts();
    now = JOY_readJoypad(JOY_1);
    if (hit & DIRS) wait = 18;
    else if (now & DIRS && !--wait) { hit |= now & DIRS; wait = 4; }
    return hit;
}

static bool held(u16 button) { return (JOY_readJoypad(JOY_1) & button) != 0; }

/* ---- text ---- */

/* one line of s from `from`: returns where the next one starts and how long this one is */
static u16 wrap(const char *s, u16 from, u16 width, u16 *len)
{
    u16 w = 0, i = from, space = 0;

    for (; s[i]; i++) {
        if (s[i] == ' ') space = i;
        w += gfx_width(s + i, 1) + 1;
        if (w > width + 1 && space > from) {
            *len = space - from;
            return space + 1;
        }
    }
    *len = i - from;
    return i;
}

static char *number(char *out, u16 n) { return out + uintToStr(n, out, 1); }

/* "3 of 12" */
static const char *page_of(u16 a, u16 b)
{
    char *p = number(small, a);
    strcpy(p, S_OF);
    number(p + strlen(p), b);
    return small;
}

/* a row of a menu: gold bar with dark letters when chosen */
static void item(s16 x, u16 y, u16 w, const char *s, bool on, bool middle)
{
    gfx_fill(x, y, w, LINE, on ? T_FILL : T_NONE);
    if (middle) gfx_center(x, y, w, s, on ? T_INK : T_TEXT);
    else gfx_str(x + 5, y, s, on ? T_INK : T_TEXT);
}

/* ---- home ---- */

static screen_t home(void)
{
    static u16 at;
    static const screen_t go[5] = { READ, BOOKLIST, SEARCH, BOOKMARKS, ABOUT };
    char last[48], marks[32];
    const char *names[5] = { last, S_BOOKS, S_SEARCH, marks, S_ABOUT };
    const u16 first = save_last == 0xFFFF;              /* nothing to continue yet */

    strcpy(last, S_CONTINUE);
    if (!first) bible_ref_text(last + strlen(last), bible_ref(save_last));
    strcpy(marks, S_MARKS);
    if (save_count) {
        strcat(marks, " (");
        strcpy(number(marks + strlen(marks), save_count), ")");
    }
    if (at < first) at = first;
    gfx_screen(PIC_COVER, 20, FALSE);
    #define HOME_Y(i) (ORIGIN + 74 + ((i) - first) * 16 + first * 8)
    for (u16 i = first; i < 5; i++) item(36, HOME_Y(i), 200, names[i], i == at, TRUE);
    gfx_show();
    for (;;) {
        const u16 k = keys(), old = at;
        if (k & BUTTON_UP) at = at == first ? 4 : at - 1;
        if (k & BUTTON_DOWN) at = at == 4 ? first : at + 1;
        if (at != old) {
            item(36, HOME_Y(old), 200, names[old], FALSE, TRUE);
            item(36, HOME_Y(at), 200, names[at], TRUE, TRUE);
            gfx_send(36, HOME_Y(old), 200, LINE);
            gfx_send(36, HOME_Y(at), 200, LINE);
            gfx_tick(0);
        }
        if (k & (BUTTON_A | BUTTON_C | BUTTON_START)) {
            gfx_tick(1);
            if (!at) {
                const ref_t r = bible_ref(save_last);
                at_book = r.book; at_chapter = r.chapter; at_verse = r.verse;
                back_to = CHAPTERLIST;
            }
            return go[at];
        }
    }
}

/* ---- books ---- */

#define OLD 39                                          /* books in the Old Testament */
#define BPAGE 20

static u16 book_page(u16 b) { return b < OLD ? b / BPAGE : 2 + (b - OLD) / BPAGE; }
static u16 page_book(u16 p) { return p < 2 ? p * BPAGE : OLD + (p - 2) * BPAGE; }
static u16 page_end(u16 p) { return p == 1 ? OLD : min(page_book(p) + BPAGE, BOOKS); }

static void book_item(u16 b, bool on, bool send)
{
    const u16 i = b - page_book(book_page(b)), x = 4 + i / 10 * 134, y = ORIGIN + 5 + i % 10 * 15;
    item(x, y, 130, book_name[b], on, FALSE);
    if (send) gfx_send(x, y, 130, LINE);
}

static void book_draw(void)
{
    const u16 p = book_page(at_book);
    gfx_clear();
    for (u16 b = page_book(p); b < page_end(p); b++) book_item(b, b == at_book, FALSE);
    gfx_header(p < 2 ? S_OLD : S_NEW, page_of(p + 1, 4));
}

static screen_t booklist(void)
{
    gfx_screen(PIC_MENU, 20, TRUE);
    book_draw();
    gfx_footer(F_BOOKS);
    gfx_show();
    for (;;) {
        const u16 k = keys(), old = at_book, p = book_page(old), first = page_book(p), end = page_end(p);
        u16 b = old;

        if (k & BUTTON_UP && b) b--;
        if (k & BUTTON_DOWN && b < BOOKS - 1) b++;
        if (k & BUTTON_RIGHT) {
            if (b - first < 10 && b + 10 < end) b += 10;
            else if (p < 3) b = min(page_book(p + 1) + (b - first) % 10, page_end(p + 1) - 1);
        }
        if (k & BUTTON_LEFT) {
            if (b - first >= 10) b -= 10;
            else if (p) b = min(page_book(p - 1) + 10 + (b - first), page_end(p - 1) - 1);
        }
        if (b != old) {
            gfx_tick(0);
            at_book = b;
            if (book_page(b) != p) { book_draw(); gfx_send_all(); }
            else { book_item(old, FALSE, TRUE); book_item(b, TRUE, TRUE); }
        }
        if (k & (BUTTON_A | BUTTON_C | BUTTON_START)) { gfx_tick(1); at_chapter = 0; return CHAPTERLIST; }
        if (k & BUTTON_B) { gfx_tick(2); return HOME; }
    }
}

/* ---- chapters ---- */

#define CPAGE 100

static void chapter_item(u16 c, bool on, bool send)
{
    const u16 i = c % CPAGE, x = 6 + i % 10 * 26, y = ORIGIN + 4 + i / 10 * 15;
    number(small, c + 1);
    item(x, y, 25, small, on, TRUE);
    if (send) gfx_send(x, y, 25, LINE);
}

static void chapter_draw(u16 n)
{
    const u16 p = at_chapter / CPAGE;
    gfx_clear();
    for (u16 c = p * CPAGE; c < min(n, (p + 1) * CPAGE); c++) chapter_item(c, c == at_chapter, FALSE);
}

static screen_t chapterlist(void)
{
    const u16 n = bible_chapters(at_book), rows = (min(n, CPAGE) + 9) / 10;

    /* the panel is only as tall as it needs to be: the picture shows below it */
    gfx_screen(at_book + 1, (rows * 15 + 8 + 7) / 8, TRUE);
    chapter_draw(n);
    strcpy(number(small, n), n == 1 ? S_CHAPTER : S_CHAPTERS);
    gfx_header(book_name[at_book], small);
    gfx_footer(F_CHAPTERS);
    gfx_show();
    for (;;) {
        const u16 k = keys(), old = at_chapter;
        u16 c = old;

        if (k & BUTTON_UP && c >= 10) c -= 10;
        if (k & BUTTON_DOWN) { if (c + 10 < n) c += 10; else if (c / 10 < (n - 1) / 10) c = n - 1; }
        if (k & BUTTON_LEFT && c) c--;
        if (k & BUTTON_RIGHT && c < n - 1) c++;
        if (c != old) {
            gfx_tick(0);
            at_chapter = c;
            if (c / CPAGE != old / CPAGE) { chapter_draw(n); gfx_send_all(); }
            else { chapter_item(old, FALSE, TRUE); chapter_item(c, TRUE, TRUE); }
        }
        if (k & (BUTTON_A | BUTTON_C | BUTTON_START)) { gfx_tick(1); at_verse = 0; back_to = CHAPTERLIST; return READ; }
        if (k & BUTTON_B) { gfx_tick(2); return BOOKLIST; }
    }
}

/* ---- reading ---- */

#define MAX_LINES 720
#define SHOWN 11                                        /* whole lines on the panel */
#define TEXT_X 7
#define TEXT_W 255

static u8 line_verse[MAX_LINES];
static u16 line_from[MAX_LINES + 1], verse_line[178], lines, top, chapter_id, verses;

/* the verse with its number in front; returns the length of the number */
static u16 verse_text(u16 v)
{
    char *p = number(text, v + 1);
    const u16 n = p - text;
    *p++ = ' ';
    bible_text(chapter_id + v, p);
    return n;
}

static void chapter_layout(void)
{
    chapter_id = bible_first(at_book, at_chapter);
    verses = bible_verses(at_book, at_chapter);
    lines = 0;
    for (u16 v = 0; v < verses; v++) {
        u16 i = 0, len;
        verse_text(v);
        verse_line[v] = lines;
        do {
            line_verse[lines] = v;
            line_from[lines++] = i;
            i = wrap(text, i, TEXT_W, &len);
        } while (text[i] && lines < MAX_LINES);
    }
    verse_line[verses] = lines;
}

static void line_bar(u16 l, bool send)
{
    gfx_fill(0, ORIGIN + l * LINE, 3, LINE, l < lines && line_verse[l] == at_verse ? T_FILL : T_NONE);
    if (send) gfx_send(0, ORIGIN + l * LINE, 3, LINE);
}

static void line_draw(u16 l, bool send)
{
    static u16 loaded = 0xFFFF, digits;                 /* verse now in `text` */
    const u16 y = ORIGIN + l * LINE;
    u16 v, from, len;
    s16 x = TEXT_X;

    if (l == 0xFFFF) { loaded = 0xFFFF; return; }       /* `text` was used for something else */
    gfx_fill(0, y, CW, LINE, T_NONE);
    if (l < lines) {
        v = line_verse[l];
        from = line_from[l];
        if (loaded != v) { digits = verse_text(v); loaded = v; }
        wrap(text, from, TEXT_W, &len);
        if (!from) {
            if (save_find(chapter_id + v) >= 0) {
                gfx_fill(x - 2, y + 2, gfx_width(text, digits) + 4, 10, T_RED);
                gfx_text(x, y, text, digits, T_TEXT);
            } else gfx_text(x, y, text, digits, T_GOLD);
            x += gfx_width(text, digits + 1) + 2;
            from = digits + 1;
            len -= digits + 1;
        }
        gfx_text(x, y, text + from, len, T_TEXT);
        line_bar(l, FALSE);
    }
    if (send) gfx_send(0, y, CW, LINE);
}

/* the strip under the last whole line */
static void strip(u16 t) { gfx_fill(0, ORIGIN + (t + SHOWN) * LINE, CW, 6, T_NONE); }

static void read_page(bool send)
{
    gfx_clear();
    for (u16 l = top; l < top + SHOWN; l++) line_draw(l, FALSE);
    if (send) gfx_send_all();
    gfx_scroll(ORIGIN + top * LINE);
}

static void read_header(void)
{
    char name[40], *p = name;
    strcpy(p, book_name[at_book]);
    p += strlen(p);
    *p++ = ' ';
    number(p, at_chapter + 1);
    strcpy(small, S_VERSE);
    strcpy(number(small + strlen(small), at_verse + 1), "/");
    number(small + strlen(small), verses);
    gfx_header(name, small);
    gfx_thumb(top, SHOWN, lines);
}

static void read_scroll(u16 to)
{
    const u16 far = to > top ? to - top : top - to;

    if (far > SHOWN) { top = to; read_page(TRUE); return; }
    while (top != to) {
        const bool down = to > top;
        const u16 y = ORIGIN + top * LINE, step = far > 4 ? 7 : 5;
        if (down) { line_draw(top + SHOWN, TRUE); strip(top + 1); gfx_send(0, y + 168, CW, 6); }
        else line_draw(top - 1, TRUE);
        for (u16 i = step; i < LINE; i += step) { gfx_scroll(down ? y + i : y - i); gfx_wait(); }
        top = down ? top + 1 : top - 1;
        gfx_scroll(ORIGIN + top * LINE);
        if (!down) { strip(top); gfx_send(0, ORIGIN + (top + SHOWN) * LINE, CW, 6); }
        gfx_wait();
    }
}

static u16 last_top(void) { return lines > SHOWN ? lines - SHOWN : 0; }

/* choose a verse of this chapter and bring it to the panel */
static void read_verse(u16 v)
{
    const u16 old = at_verse, a = verse_line[v], b = verse_line[v + 1] - 1;
    u16 to = top;

    at_verse = v;
    for (u16 l = verse_line[old]; l < verse_line[old + 1]; l++) if (l >= top && l < top + SHOWN) line_bar(l, TRUE);
    for (u16 l = a; l <= b; l++) if (l >= top && l < top + SHOWN) line_bar(l, TRUE);
    if (b >= top + SHOWN) to = b - SHOWN + 1;
    if (a < to) to = a;
    read_scroll(to);
    read_header();
}

/* another chapter of the same book keeps the picture: only the text changes */
static bool read_open(s16 step, bool at_end)
{
    const u16 book = at_book;

    if (step > 0) {
        if (at_chapter + 1 < bible_chapters(at_book)) at_chapter++;
        else if (at_book < BOOKS - 1) { at_book++; at_chapter = 0; }
        else return FALSE;
    } else if (step < 0) {
        if (at_chapter) at_chapter--;
        else if (at_book) { at_book--; at_chapter = bible_chapters(at_book) - 1; }
        else return FALSE;
    }
    if (!step || book != at_book) gfx_screen(at_book + 1, 20, TRUE);
    chapter_layout();
    if (step) at_verse = at_end ? verses - 1 : 0;
    if (at_verse >= verses) at_verse = 0;
    line_draw(0xFFFF, FALSE);
    top = at_end ? last_top() : min(verse_line[at_verse], last_top());
    if (!step || book != at_book) {
        read_page(FALSE);
        read_header();
        gfx_footer(F_READ);
        gfx_show();
    } else {
        read_page(TRUE);
        read_header();
    }
    return TRUE;
}

static void read_store(void)
{
    const u16 id = chapter_id + at_verse;
    if (id != save_last) { save_last = id; save_store(); }
}

static screen_t reading(void)
{
    u16 idle = 0;

    read_open(0, FALSE);
    for (;;) {
        const u16 k = keys();

        idle = k ? 0 : idle + 1;
        if (idle == 120) read_store();                  /* so that switching off does not lose the place */
        if (k & BUTTON_DOWN) {
            if (at_verse + 1 < verses) read_verse(at_verse + 1);
            else if (top < last_top()) { read_scroll(last_top()); read_header(); }
            else if (!held(BUTTON_UP)) read_open(1, FALSE);
        } else if (k & BUTTON_UP) {
            if (at_verse) read_verse(at_verse - 1);
            else if (top) { read_scroll(0); read_header(); }
            else read_open(-1, TRUE);
        } else if (k & (BUTTON_RIGHT | BUTTON_LEFT)) {
            const bool right = (k & BUTTON_RIGHT) != 0;
            gfx_tick(0);
            if (right ? top >= last_top() : !top) read_open(right ? 1 : -1, !right);
            else {
                top = right ? min(top + SHOWN, last_top()) : top > SHOWN ? top - SHOWN : 0;
                at_verse = line_verse[top];
                if (verse_line[at_verse] < top && at_verse + 1 < verses && verse_line[at_verse + 1] < top + SHOWN) at_verse++;
                read_page(TRUE);
                read_header();
            }
        } else if (k & BUTTON_A) {
            const u16 l = verse_line[at_verse];
            if (!save_toggle(chapter_id + at_verse)) gfx_header(S_FULL, "");
            else {
                gfx_tick(1);
                if (l >= top && l < top + SHOWN) line_draw(l, TRUE);
            }
        } else if (k & (BUTTON_C | BUTTON_Z)) { gfx_tick(0); read_open(1, FALSE); }
        else if (k & BUTTON_X) { gfx_tick(0); read_open(-1, FALSE); }
        else if (k & BUTTON_START) { gfx_tick(2); read_store(); return HOME; }
        else if (k & BUTTON_B) { gfx_tick(2); read_store(); return back_to; }
    }
}

/* ---- search ---- */

#define QUERY 30
#define HINTS 6

static char query[QUERY + 2];
static u16 results, hint[HINTS], hints;
static u16 result_at;                                   /* verse chosen on the list */

static const char *last_word(void)
{
    const char *p = query, *w = query;
    for (; *p; p++) if (*p == ' ') w = p + 1;
    return w;
}

/* the most used words that start like the one being typed */
static void find_hints(void)
{
    u16 use[HINTS], n, a;
    const char *w = last_word();

    hints = 0;
    if (!*w) return;
    a = word_find(w, &n);
    for (u16 i = a; i < a + n; i++) {
        const u16 u = word_uses(i);
        u16 at = hints;
        if (hints == HINTS && u <= use[HINTS - 1]) continue;
        while (at && use[at - 1] < u) at--;
        if (hints < HINTS) hints++;
        for (u16 j = hints - 1; j > at; j--) { use[j] = use[j - 1]; hint[j] = hint[j - 1]; }
        use[at] = u;
        hint[at] = i;
    }
}

#define KEY_X(i) (6 + (i) % 7 * 21)
#define KEY_Y(i) (ORIGIN + 32 + (i) / 7 * 20)
#define HINT_X 158
#define HINT_Y(i) (ORIGIN + 29 + (i) * 14)

static void key_draw(u16 i, bool on, bool send)         /* 0-25 letters, 26 space, 27 erase */
{
    char s[2] = { 'A' + i, 0 };
    const u16 x = KEY_X(i), y = KEY_Y(i);

    gfx_fill(x, y, 19, 17, on ? T_FILL : T_BOX);
    if (i < 26) gfx_center(x, y + 1, 19, s, on ? T_INK : T_TEXT);
    else if (i == 26) {
        gfx_fill(x + 4, y + 11, 11, 2, on ? T_INK : T_TEXT);
        gfx_fill(x + 4, y + 8, 2, 3, on ? T_INK : T_TEXT);
        gfx_fill(x + 13, y + 8, 2, 3, on ? T_INK : T_TEXT);
    } else gfx_center(x, y + 1, 19, "\001", on ? T_INK : T_TEXT);
    if (send) gfx_send(x, y, 19, 17);
}

static void hint_draw(u16 i, bool on)
{
    char s[WORD_MAX + 40];
    gfx_fill(HINT_X, HINT_Y(i), 108, LINE, on ? T_FILL : T_NONE);
    if (i < hints) {
        word_get(hint[i], s);
        gfx_str(HINT_X + 4, HINT_Y(i), s, on ? T_INK : T_TEXT);
    }
}

static void query_draw(void)
{
    s16 x;
    gfx_fill(4, ORIGIN + 6, 262, 18, T_BOX);
    x = gfx_str(10, ORIGIN + 8, query, T_TEXT);
    gfx_fill(x + 1, ORIGIN + 10, 2, 11, T_GOLD);
    find_hints();
    for (u16 i = 0; i < HINTS; i++) hint_draw(i, FALSE);
}

static void query_add(char c)
{
    const u16 n = strlen(query);
    if (n >= QUERY || (c == ' ' && (!n || query[n - 1] == ' ')) || gfx_width(query, n) > 236) return;
    query[n] = c;
    query[n + 1] = 0;
}

static screen_t search(void)
{
    static u16 key;
    s16 on_hint = -1;

    gfx_screen(PIC_MENU, 20, TRUE);
    query_draw();
    for (u16 i = 0; i < 28; i++) key_draw(i, i == key, FALSE);
    gfx_str(6, ORIGIN + 118, S_HINT1, T_GOLD);
    gfx_str(6, ORIGIN + 134, S_HINT2, T_DIM);
    gfx_header(S_SEARCH, S_WORDS);
    gfx_footer(F_SEARCH);
    gfx_show();
    for (;;) {
        const u16 k = keys(), old = key;
        const s16 old_hint = on_hint;
        bool changed = FALSE;

        if (on_hint < 0) {
            if (k & BUTTON_UP) key = key < 7 ? key + 21 : key - 7;
            if (k & BUTTON_DOWN) key = key > 20 ? key - 21 : key + 7;
            if (k & BUTTON_LEFT && key % 7) key--;
            if (k & BUTTON_RIGHT) {
                if (key % 7 < 6) key++;
                else if (hints) on_hint = min(key / 7 * 3 / 2, hints - 1);
            }
        } else {
            if (k & BUTTON_UP && on_hint) on_hint--;
            if (k & BUTTON_DOWN && on_hint < hints - 1) on_hint++;
            if (k & BUTTON_LEFT) on_hint = -1;
        }
        if (k & BUTTON_A) {
            gfx_tick(1);
            if (on_hint >= 0) {
                word_get(hint[on_hint], (char *)last_word());
                query_add(' ');
                on_hint = -1;
            } else if (key < 26) query_add('A' + key);
            else if (key == 26) query_add(' ');
            else if (*query) query[strlen(query) - 1] = 0;
            changed = TRUE;
        }
        if (k & BUTTON_C) { query_add(' '); changed = TRUE; }
        if (k & BUTTON_B) {
            gfx_tick(2);
            if (!*query) return HOME;
            query[strlen(query) - 1] = 0;
            on_hint = -1;
            changed = TRUE;
        }
        if (k & BUTTON_START && *query) {
            gfx_tick(1);
            results = search_run(query);
            result_at = search_next(0);
            return RESULTS;
        }
        if (key != old || on_hint != old_hint) {
            if (!(k & BUTTON_A)) gfx_tick(0);
            key_draw(old, FALSE, old != key || on_hint >= 0);
            key_draw(key, on_hint < 0, TRUE);
        }
        if (changed) {
            query_draw();
            gfx_send(0, ORIGIN + 6, CW, 18);
            gfx_send(HINT_X, HINT_Y(0), 108, HINTS * LINE);
        } else if (on_hint != old_hint) {
            if (old_hint >= 0) { hint_draw(old_hint, FALSE); gfx_send(HINT_X, HINT_Y(old_hint), 108, LINE); }
            if (on_hint >= 0) { hint_draw(on_hint, TRUE); gfx_send(HINT_X, HINT_Y(on_hint), 108, LINE); }
        }
    }
}

static bool starts(const char *w, const char *with)
{
    while (*with) if (*w++ != *with++) return FALSE;
    return TRUE;
}

/* does the word at s belong to the search? (returns its length) */
static u16 word_match(const char *s, bool *hit)
{
    char w[WORD_MAX + 2];
    u16 n = 0;
    const char *q = query;

    while (plain(s[n])) { if (n < WORD_MAX) w[n] = plain(s[n]); n++; }
    w[min(n, WORD_MAX)] = 0;
    *hit = FALSE;
    while (n && *q) {
        u16 i = 0, count;
        char whole[WORD_MAX + 2];
        while (q[i] && q[i] != ' ') { if (i < WORD_MAX) whole[i] = q[i]; i++; }
        whole[min(i, WORD_MAX)] = 0;
        if (i && starts(w, whole)) {
            if (n == i) { *hit = TRUE; return n; }
            const u16 a = word_find(whole, &count);     /* the search used it as a beginning only if no such word exists */
            word_get(a, whole);
            if (whole[i]) { *hit = TRUE; return n; }
        }
        q += i;
        while (*q == ' ') q++;
    }
    return n;
}

static void text_marked(s16 x, u16 y, const char *s, u16 len)
{
    u16 i = 0;
    while (i < len) {
        bool hit;
        u16 n = word_match(s + i, &hit);
        if (!n) { n = 1; hit = FALSE; }
        x = gfx_text(x, y, s + i, min(n, len - i), hit ? T_GOLD : T_DIM);
        i += n;
    }
}

#define RROWS 3
#define RPITCH 53

static u16 rows_id[RROWS], rows_n;

static void result_draw(u16 row, bool all)
{
    const u16 y = ORIGIN + 2 + row * RPITCH, id = rows_id[row];
    const bool on = id == result_at;
    char name[40];
    u16 w, len, i, from = 0;

    bible_ref_text(name, bible_ref(id));
    w = gfx_width(name, strlen(name)) + 10;
    gfx_fill(4, y, 200, LINE, T_NONE);
    if (on) gfx_fill(4, y, w, LINE, T_FILL);
    gfx_str(9, y, name, on ? T_INK : T_GOLD);
    if (!all) { gfx_send(4, y, 200, LINE); return; }
    bible_text(id, text + 3);
    for (i = 3; text[i]; ) {                            /* start near the first word found */
        bool hit;
        const u16 n = word_match(text + i, &hit);
        if (hit) break;
        i += n ? n : 1;
    }
    if (i > 60 && text[i]) {
        for (from = i - 36; text[from] != ' '; from++);
        from -= 2;
        text[from] = text[from + 1] = text[from + 2] = '.';
    } else from = 3;
    for (u16 l = 0; l < 2 && text[from]; l++) {
        i = wrap(text, from, 250, &len);
        if (l && text[i]) {                             /* there is more */
            i = wrap(text, from, 240, &len);
            gfx_str(9 + gfx_width(text + from, len) + 1, y + 29, "...", T_DIM);
        }
        text_marked(9, y + 15 + l * LINE, text + from, len);
        from = i;
    }
}

static u16 results_page(void)                           /* number of the chosen one, and the page around it */
{
    u16 n = 0, v;

    for (v = search_next(0); v != result_at; v = search_next(v + 1)) n++;
    for (u16 i = n % RROWS; i; i--) v = search_prev(v);
    gfx_clear();
    for (rows_n = 0; rows_n < RROWS && v != 0xFFFF; v = search_next(v + 1)) rows_id[rows_n++] = v;
    for (u16 i = 0; i < rows_n; i++) result_draw(i, TRUE);
    gfx_thumb(n / RROWS, 1, (results + RROWS - 1) / RROWS);
    return n;
}

static screen_t resultlist(void)
{
    u16 n = 0;

    gfx_screen(PIC_MENU, 20, TRUE);
    if (results) n = results_page();
    else {
        gfx_center(0, ORIGIN + 56, CW, S_NOTHING, T_TEXT);
        gfx_center(0, ORIGIN + 74, CW, S_NOTHING2, T_DIM);
    }
    gfx_header(query, results ? page_of(n + 1, results) : "");
    gfx_footer(results ? F_RESULTS : F_NOMARKS);
    gfx_show();
    for (;;) {
        const u16 k = keys(), old = n;

        if (k & (BUTTON_B | BUTTON_START)) { gfx_tick(2); return k & BUTTON_B ? SEARCH : HOME; }
        if (!results) continue;
        if (k & BUTTON_DOWN && n + 1 < results) n++;
        if (k & BUTTON_UP && n) n--;
        if (k & BUTTON_RIGHT && n / RROWS < (results - 1) / RROWS) n = min((n / RROWS + 1) * RROWS, results - 1);
        if (k & BUTTON_LEFT) n = n >= RROWS ? (n / RROWS - 1) * RROWS : 0;
        if (n != old) {
            gfx_tick(0);
            if (n / RROWS == old / RROWS) {
                result_at = rows_id[n % RROWS];
                result_draw(old % RROWS, FALSE);
                result_draw(n % RROWS, FALSE);
            } else {
                for (u16 i = old; i < n; i++) result_at = search_next(result_at + 1);
                for (u16 i = n; i < old; i++) result_at = search_prev(result_at);
                results_page();
                gfx_send_all();
            }
            gfx_header(query, page_of(n + 1, results));
        }
        if (k & (BUTTON_A | BUTTON_C)) {
            const ref_t r = bible_ref(result_at);
            gfx_tick(1);
            at_book = r.book; at_chapter = r.chapter; at_verse = r.verse;
            back_to = RESULTS;
            return READ;
        }
    }
}

/* ---- bookmarks ---- */

#define MROWS 5
#define MPITCH 32

static void mark_draw(u16 i, u16 at, bool all)
{
    const u16 y = ORIGIN + 1 + i % MROWS * MPITCH;
    char name[40];
    u16 len;

    bible_ref_text(name, bible_ref(save_marks[i]));
    gfx_fill(4, y, 200, LINE, T_NONE);
    if (i == at) gfx_fill(4, y, gfx_width(name, strlen(name)) + 10, LINE, T_FILL);
    gfx_str(9, y, name, i == at ? T_INK : T_GOLD);
    if (!all) { gfx_send(4, y, 200, LINE); return; }
    bible_text(save_marks[i], text);
    if (text[wrap(text, 0, 250, &len)]) {
        wrap(text, 0, 240, &len);
        gfx_str(9 + gfx_width(text, len) + 1, y + LINE, "...", T_DIM);
    }
    gfx_text(9, y + LINE, text, len, T_DIM);
}

static void marks_page(u16 at)
{
    gfx_clear();
    if (!save_count) {
        gfx_center(0, ORIGIN + 56, CW, S_NOMARKS, T_TEXT);
        gfx_center(0, ORIGIN + 74, CW, S_NOMARKS2, T_DIM);
    }
    for (u16 i = at / MROWS * MROWS; i < save_count && i < (at / MROWS + 1) * MROWS; i++) mark_draw(i, at, TRUE);
    gfx_thumb(at / MROWS, 1, (save_count + MROWS - 1) / MROWS);
}

static screen_t bookmarks(void)
{
    static u16 at;

    if (at >= save_count) at = 0;
    gfx_screen(PIC_MENU, 20, TRUE);
    marks_page(at);
    gfx_header(S_MARKS, save_count ? page_of(at + 1, save_count) : "");
    gfx_footer(save_count ? F_MARKS : F_NOMARKS);
    gfx_show();
    for (;;) {
        const u16 k = keys(), old = at;

        if (k & (BUTTON_B | BUTTON_START)) { gfx_tick(2); return HOME; }
        if (!save_count) continue;
        if (k & BUTTON_DOWN && at + 1 < save_count) at++;
        if (k & BUTTON_UP && at) at--;
        if (k & BUTTON_RIGHT) at = min(at + MROWS, save_count - 1);
        if (k & BUTTON_LEFT) at = at > MROWS ? at - MROWS : 0;
        if (k & BUTTON_C) {
            gfx_tick(2);
            save_remove(at);
            if (at && at >= save_count) at--;
            marks_page(at);
            gfx_send_all();
            gfx_header(S_MARKS, save_count ? page_of(at + 1, save_count) : "");
            if (!save_count) gfx_footer(F_NOMARKS);
        } else if (at != old) {
            gfx_tick(0);
            if (at / MROWS == old / MROWS) { mark_draw(old, at, FALSE); mark_draw(at, at, FALSE); }
            else { marks_page(at); gfx_send_all(); }
            gfx_header(S_MARKS, page_of(at + 1, save_count));
        } else if (k & BUTTON_A) {
            const ref_t r = bible_ref(save_marks[at]);
            gfx_tick(1);
            at_book = r.book; at_chapter = r.chapter; at_verse = r.verse;
            back_to = BOOKMARKS;
            return READ;
        }
    }
}

/* ---- about ---- */

static screen_t about(void)
{
    static const char *const help[5][2] = {
        { "\003 \004", A_K1 }, { "\001 \002", A_K2 }, { "A", A_K3 }, { "C", A_K4 }, { "START", A_K5 }
    };

    gfx_screen(PIC_MENU, 20, TRUE);
    gfx_str(8, ORIGIN + 4, A_1, T_TEXT);
    gfx_str(8, ORIGIN + 19, A_2, T_DIM);
    gfx_str(8, ORIGIN + 34, A_3, T_DIM);
    gfx_str(8, ORIGIN + 54, A_4, T_GOLD);
    for (u16 i = 0; i < 5; i++) {
        const u16 y = ORIGIN + 71 + i * 17;
        gfx_fill(8, y, 44, 15, T_BOX);
        gfx_center(8, y, 44, help[i][0], T_TEXT);
        gfx_str(58, y, help[i][1], T_TEXT);
    }
    gfx_header(S_ABOUT_T, VERSION);
    gfx_footer(F_NOMARKS);
    gfx_show();
    while (!(keys() & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)));
    gfx_tick(2);
    return HOME;
}

int main(bool hard)
{
    static screen_t (*const run[])(void) = { home, booklist, chapterlist, reading, search, resultlist, bookmarks, about };
    screen_t s = HOME;

    (void)hard;
    gfx_init();
    bible_init();
    save_load();
    JOY_setEventHandler(pad_event);
    for (;;) {
        s = run[s]();
        pressed = 0;
    }
}
