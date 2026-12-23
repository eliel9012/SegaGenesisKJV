/* Screen: a picture on plane B, a software text canvas on plane A, title and help bars drawn into plane B.
 *
 * Plane B tiles outside the panel are opaque with high priority, so they cover the canvas: text scrolls behind the bars
 * without raster tricks. Inside the panel the same tiles use a darker palette and low priority.
 * The canvas is CW x CH pixels and wraps vertically; y is a "virtual" line, gfx_scroll() picks the one at the panel top.
 */
#ifndef GFX_H
#define GFX_H
#include <genesis.h>

#define CTW 34                      /* canvas size in tiles */
#define CTH 22
#define CW (CTW * 8)
#define CH (CTH * 8)
#define ORIGIN 22528                /* virtual line of the panel top after gfx_panel(): multiple of 176 and 256 */
#define PANEL_Y 32
#define LINE 14                     /* text line height */
#define GLYPH_H 13

enum { T_NONE, T_TEXT, T_GOLD, T_DIM, T_FILL, T_INK, T_RED, T_BAR, T_EDGE, T_BOX };

#define PIC_MENU 0                  /* 1-66 = books */
#define PIC_COVER 67

void gfx_init(void);
void gfx_wait(void);                                  /* end of frame: sends what was queued */
void gfx_screen(u16 pic, u16 panel_rows, bool shade); /* fade out, new picture and panel (0-20 rows of tiles) */
void gfx_show(void);                                  /* send the canvas and fade in */

void gfx_clear(void);
void gfx_fill(s16 x, u16 y, u16 w, u16 h, u16 colour);
u16  gfx_width(const char *s, u16 len);
s16  gfx_text(s16 x, u16 y, const char *s, u16 len, u16 colour);   /* returns the next x */
s16  gfx_str(s16 x, u16 y, const char *s, u16 colour);
void gfx_center(s16 x, u16 y, u16 w, const char *s, u16 colour);
void gfx_send(s16 x, u16 y, u16 w, u16 h);            /* queue part of the canvas; may wait for frames */
void gfx_send_all(void);
void gfx_scroll(u16 y);

void gfx_header(const char *left, const char *right);
void gfx_footer(const char *s);                       /* "\001" + key + "\002" + text ... */
void gfx_thumb(u16 pos, u16 size, u16 total);         /* scroll bar; total 0 hides it */
void gfx_tick(u16 kind);                              /* short PSG click: 0 move, 1 accept, 2 back */
#endif
