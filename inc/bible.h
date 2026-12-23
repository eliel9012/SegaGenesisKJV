/* The packed text (format in tools/gen_text.py). Verses are numbered 0..VERSES-1 through the whole Bible. */
#ifndef BIBLE_H
#define BIBLE_H
#include <genesis.h>
#ifdef LANG_PT
#include "../res/text-pt/text.h"
#else
#include "../res/text-en/text.h"
#endif


#define BOOKS 66
#define VERSE_MAX 640               /* longest verse, with room for its number */
#define WORD_MAX 24

typedef struct { u16 book, chapter, verse; } ref_t;     /* all from 0 */

extern const char *const book_name[BOOKS];

void bible_init(void);
u16  bible_chapters(u16 book);
u16  bible_first(u16 book, u16 chapter);                /* number of the first verse */
u16  bible_verses(u16 book, u16 chapter);
ref_t bible_ref(u16 id);
char *bible_ref_text(char *out, ref_t r);               /* "Genesis 1:1"; returns the end */
u16  bible_text(u16 id, char *out);                     /* returns the length */

/* search: words are plain capitals */
char plain(char c);                                     /* 'á' -> 'A'; 0 if it is not a letter or digit */
u16  word_find(const char *prefix, u16 *count);         /* first word with the prefix, and how many there are */
void word_get(u16 word, char *out);
u16  word_uses(u16 word);
u16  search_run(const char *query);                     /* number of verses found */
u16  search_next(u16 from);                             /* first verse found with number >= from, or 0xFFFF */
u16  search_prev(u16 from);                             /* last verse found with number < from */
#endif
