#include "gfx.h"
#include "font.h"

/* VRAM, in tiles: 0 empty, 1-15 lines and scroll bar, picture, canvas; planes at C000/E000, bars in the gaps after them */
#define V_LINE   1
#define V_THUMB  4
#define V_PIC    16
#define PIC_MAX  740
#define V_CANVAS (V_PIC + PIC_MAX)
#define V_HEAD   (0xD000 / 32)
#define V_FOOT   (0xF000 / 32)
#define A_HSCR   0xDC00
#define A_SPR    0xFC00
#define BAR_TW   38
#define BAR_W    (BAR_TW * 8)

extern const u8 *const pic_table[][2];

/* tiles by column: a glyph is drawn going straight down. The picture is unpacked here too, so make it big enough */
static u32 canvas[CTW * CTH * 8] __attribute__((aligned(4)));
static u32 bar[BAR_TW * 2 * 8];
static u32 spread[256];                         /* 8 pixels: one bit -> one nibble */
static u16 pal[64];
static u16 row_of[32];                          /* canvas row shown by each row of plane A */
static u16 panel_rows, foot_row, top_line;

static const u16 text_pal[16] = {
    0x000, 0xEEE, 0x4CE, 0xAAA, 0x4AE, 0x410, 0x24E, 0x620, 0x28A, 0x831
};

static const u32 lines[5][8] = {
    { 0x44800000, 0x44800000, 0x44800000, 0x44800000, 0x44800000, 0x44800000, 0x44800000, 0x44800000 },   /* left */
    { 0x00000844, 0x00000844, 0x00000844, 0x00000844, 0x00000844, 0x00000844, 0x00000844, 0x00000844 },   /* right */
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000 },   /* thumb */
    { 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000, 0x04440000 }
};

static u16 ticking;

void gfx_wait(void)
{
    SYS_doVBlankProcess();
    if (ticking && !--ticking) PSG_setEnvelope(0, 15);
}

void gfx_init(void)
{
    for (u16 i = 0; i < 256; i++) {
        u32 v = 0;
        for (u16 b = 0; b < 8; b++)
            if (i & (0x80 >> b)) v |= 0xF0000000UL >> (b * 4);
        spread[i] = v;
    }
    VDP_setEnable(FALSE);
    VDP_setScreenWidth320();
    VDP_setPlaneSize(64, 32, FALSE);
    VDP_setBGAAddress(0xC000);
    VDP_setWindowAddress(0xC000);
    VDP_setBGBAddress(0xE000);
    VDP_setHScrollTableAddress(A_HSCR);
    VDP_setSpriteListAddress(A_SPR);
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    DMA_initEx(160, 0, 0);
    DMA_setMaxTransferSize(0);
    VDP_fillTileMap(BG_A, 0, 0, 64 * 32);
    VDP_fillTileMap(BG_B, 0, 0, 64 * 32);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    VDP_loadTileData(lines[0], V_LINE, 5, CPU);
    VDP_clearSprites();
    VDP_updateSprites(1, CPU);
    PAL_setColors(0, pal, 64, CPU);
    memcpy(pal + 32, text_pal, 32);
    memcpy(pal + 48, text_pal, 32);
    /* the frame: two columns of plane A, the same on every row, so scrolling does not move them */
    for (u16 y = 0; y < 32; y++) {
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL2, 0, 0, 0, V_LINE), 1, y);
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL2, 0, 0, 0, V_LINE + 1), 38, y);
        row_of[y] = 0xFF;
    }
    VDP_setEnable(TRUE);
}

/* ---- canvas ---- */

void gfx_clear(void)
{
    memsetU32(canvas, 0, CTW * CTH * 8);
}

void gfx_fill(s16 x, u16 y, u16 w, u16 h, u16 colour)
{
    const u32 c = colour * 0x11111111UL;

    y %= CH;
    while (w) {
        const u16 in = x & 7, n = min(8 - in, w);
        const u32 m = (n == 8 ? 0xFFFFFFFFUL : ((1UL << (n * 4)) - 1) << ((8 - in - n) * 4));
        u32 *p = canvas + (x >> 3) * CH + y, v = c & m, k = ~m;
        u16 left = CH - y;

        for (u16 i = h; i; i--) {
            *p = (*p & k) | v;
            p++;
            if (!--left) { p -= CH; left = CH; }
        }
        x += n;
        w -= n;
    }
}

u16 gfx_width(const char *s, u16 len)
{
    u16 w = 0;
    while (len--) {
        const u16 g = font_width[(u8)*s++];
        if (g) w += g + 1;
    }
    return w ? w - 1 : 0;
}

/* draw on a surface stored by columns of `height` lines; `y` wraps when it reaches the end */
static s16 draw(u32 *surface, u16 height, u16 width, s16 x, u16 y, const char *s, u16 len, u16 colour)
{
    const u32 c = colour * 0x11111111UL;

    while (len--) {
        const u8 ch = *s++;
        const u16 g = font_width[ch];

        if (!g) continue;
        if (x + g > width) break;
        if (ch != ' ') {
            const u16 *bits = font_bits[ch], sh = x & 7;
            u32 *p = surface + (x >> 3) * height + y;
            const u16 *end = bits + FONT_ROWS;
            const u16 room = height - y;
            const u16 *wrap = room < FONT_ROWS ? bits + room : NULL;
            const bool third = sh + g > 16, second = sh + g > 8;

            while (bits < end) {
                const u16 b = *bits;
                if (bits == wrap) p -= height;
                bits++;
                if (b) {
                    const u32 v = ((u32)b << 8) >> sh;
                    u32 m = spread[(u8)(v >> 16)];
                    if (m) *p = (*p & ~m) | (c & m);
                    if (second) {
                        m = spread[(u8)(v >> 8)];
                        if (m) p[height] = (p[height] & ~m) | (c & m);
                        if (third && (m = spread[(u8)v])) p[height * 2] = (p[height * 2] & ~m) | (c & m);
                    }
                }
                p++;
            }
        }
        x += g + 1;
    }
    return x;
}

s16 gfx_text(s16 x, u16 y, const char *s, u16 len, u16 colour)
{
    return draw(canvas, CH, CW, x, y % CH, s, len, colour);
}

s16 gfx_str(s16 x, u16 y, const char *s, u16 colour)
{
    return gfx_text(x, y, s, strlen(s), colour);
}

void gfx_center(s16 x, u16 y, u16 w, const char *s, u16 colour)
{
    const u16 n = strlen(s);
    gfx_text(x + ((w - gfx_width(s, n) + 1) >> 1), y, s, n, colour);
}

static void queue(const u32 *src, u16 tile, u16 n)
{
    if (DMA_getQueueSize() > 150 || DMA_getQueueTransferSize() + n * 32 > 6600) gfx_wait();
    DMA_queueDma(DMA_VRAM, (void *)src, tile * 32, n * 16, 2);
}

void gfx_send(s16 x, u16 y, u16 w, u16 h)
{
    const u16 r0 = (y % CH) >> 3, r1 = r0 + (((y & 7) + h + 7) >> 3), c1 = (x + w + 7) >> 3;

    if (x < 0) x = 0;
    if (r1 - r0 >= CTH) {
        for (u16 c = x >> 3; c < c1; c++) queue(canvas + c * CH, V_CANVAS + c * CTH, CTH);
        return;
    }
    for (u16 c = x >> 3; c < c1 && c < CTW; c++) {
        const u16 a = min(r1, CTH);
        queue(canvas + c * CH + r0 * 8, V_CANVAS + c * CTH + r0, a - r0);
        if (r1 > CTH) queue(canvas + c * CH, V_CANVAS + c * CTH, r1 - CTH);
    }
}

void gfx_send_all(void)
{
    for (u16 c = 0; c < CTW; c += 9) {
        const u16 n = min(9, CTW - c);
        queue(canvas + c * CH, V_CANVAS + c * CTH, n * CTH);
    }
}

void gfx_scroll(u16 y)
{
    static u16 map[21][CTW];                    /* the queue reads it at vertical blank */
    const u16 first = y >> 3;
    u16 used = 0;

    for (u16 r = first; r < first + 21; r++) {
        const u16 on = r & 31, row = r % CTH;
        if (row_of[on] == row) continue;
        row_of[on] = row;
        for (u16 c = 0; c < CTW; c++) map[used][c] = TILE_ATTR_FULL(PAL2, 0, 0, 0, V_CANVAS + c * CTH + row);
        DMA_queueDma(DMA_VRAM, map[used], 0xC000 + ((on * 64 + 3) * 2), CTW, 2);
        used++;
    }
    top_line = y;
    VDP_setVerticalScrollVSync(BG_A, y - PANEL_Y);
}

/* ---- picture ---- */

static u16 darker(u16 c)
{
    static const u8 rg[8] = { 0, 0, 0, 1, 1, 1, 2, 2 }, bl[8] = { 0, 1, 1, 1, 2, 2, 3, 3 };
    return rg[c >> 1 & 7] << 1 | rg[c >> 5 & 7] << 5 | bl[c >> 9 & 7] << 9;
}

void gfx_screen(u16 pic, u16 rows, bool shade)
{
    static u16 now = 0xFFFF;
    const bool cover = pic == PIC_COVER;
    u16 line[40];
    const u16 *map;

    do gfx_wait(); while (ticking);             /* what was queued from the canvas goes first */
    if (now != pic) {                           /* unpacking takes a third of a second: do it before going dark */
        now = pic;
        const u16 n = aplib_unpack((u8 *)pic_table[pic][0], (u8 *)canvas) / 32;
        PAL_fadeOutAll(5, FALSE);
        for (u16 i = 0; i < n; i += 200) {
            VDP_loadTileData(canvas + i * 8, V_PIC + i, min(200, n - i), DMA_QUEUE);
            gfx_wait();
        }
    } else PAL_fadeOutAll(5, FALSE);
    gfx_thumb(0, 0, 0);
    aplib_unpack((u8 *)pic_table[pic][1], (u8 *)canvas);
    memcpy(pal, canvas, 32);
    for (u16 i = 0; i < 16; i++) pal[16 + i] = shade ? darker(pal[i]) : pal[i];
    map = (u16 *)canvas + 16;
    panel_rows = rows;
    foot_row = 4 + rows;
    for (u16 y = 0; y < 28; y++) {
        for (u16 x = 0; x < 40; x++) {
            u16 t = *map++;
            const bool in = x >= 1 && x < 39;
            if (in && !cover && (y == 2 || y == 3)) t = TILE_ATTR_FULL(PAL3, 1, 0, 0, V_HEAD + (x - 1) * 2 + (y - 2));
            else if (in && !cover && (y == foot_row || y == foot_row + 1)) t = TILE_ATTR_FULL(PAL3, 1, 0, 0, V_FOOT + (x - 1) * 2 + (y - foot_row));
            else if (in && y >= 4 && y < foot_row) t = (t + V_PIC) | TILE_ATTR(PAL1, 0, 0, 0);
            else t = (t + V_PIC) | TILE_ATTR(PAL0, 1, 0, 0);
            line[x] = t;
        }
        VDP_setTileMapDataRow(BG_B, line, y, 0, 40, CPU);
    }
    /* the cover has no frame */
    for (u16 y = 0; y < 32; y++) {
        VDP_setTileMapXY(BG_A, cover ? 0 : TILE_ATTR_FULL(PAL2, 0, 0, 0, V_LINE), 1, y);
        VDP_setTileMapXY(BG_A, cover ? 0 : TILE_ATTR_FULL(PAL2, 0, 0, 0, V_LINE + 1), 38, y);
    }
    gfx_clear();
    gfx_scroll(ORIGIN);
}

void gfx_show(void)
{
    gfx_send_all();
    gfx_wait();
    PAL_fadeInAll(pal, 6, FALSE);
}

/* ---- bars ---- */

static void bar_begin(void)
{
    u32 *p = bar;
    for (u16 c = 0; c < BAR_TW; c++) {
        *p++ = 0x44444444;
        *p++ = 0x88888888;
        for (u16 i = 0; i < 12; i++) *p++ = c == 0 ? 0x44877777 : c == BAR_TW - 1 ? 0x77777844 : 0x77777777;
        *p++ = 0x88888888;
        *p++ = 0x44444444;
    }
}

static void bar_end(u16 tile)
{
    queue(bar, tile, BAR_TW * 2);
    gfx_wait();                                 /* the same buffer is used by both bars */
}

/* two rows less than a text line: accents on capitals touch the edge line, so draw one row up */
void gfx_header(const char *left, const char *right)
{
    const u16 n = strlen(left), m = strlen(right);
    bar_begin();
    draw(bar, 16, BAR_W, 8, 1, left, n, T_GOLD);
    draw(bar, 16, BAR_W, BAR_W - 8 - gfx_width(right, m), 1, right, m, T_DIM);
    bar_end(V_HEAD);
}

void gfx_footer(const char *s)
{
    s16 x = 8;
    u16 colour = T_DIM;

    bar_begin();
    for (; *s; s++) {
        if (*s == '{') { colour = T_GOLD; continue; }
        if (*s == '}') { colour = T_DIM; x += 4; continue; }
        if (*s == '|') { x += 10; continue; }
        x = draw(bar, 16, BAR_W, x, 1, s, 1, colour);
    }
    bar_end(V_FOOT);
}

void gfx_thumb(u16 pos, u16 size, u16 total)
{
    if (!total || size >= total) {
        VDP_setSprite(0, 0, -64, SPRITE_SIZE(1, 1), 0);
    } else {
        const u16 y = PANEL_Y + 2 + (u32)pos * (panel_rows * 8 - 20) / (total - size);
        VDP_setSprite(0, 293, y, SPRITE_SIZE(1, 2), TILE_ATTR_FULL(PAL3, 1, 0, 0, V_THUMB));
    }
    VDP_updateSprites(1, DMA_QUEUE);
}

void gfx_tick(u16 kind)
{
    static const u16 freq[3] = { 1200, 1700, 800 };
    PSG_setFrequency(0, freq[kind]);
    PSG_setEnvelope(0, 9);
    ticking = 2;
}
