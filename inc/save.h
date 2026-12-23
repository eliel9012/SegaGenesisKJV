/* Last position and bookmarks in the cartridge's battery RAM */
#ifndef SAVE_H
#define SAVE_H
#include <genesis.h>
#define MARKS 40
extern u16 save_last;                                   /* verse number, 0xFFFF = never read */
extern u16 save_marks[MARKS], save_count;               /* in Bible order */
void save_load(void);
void save_store(void);
s16  save_find(u16 id);                                 /* index or -1 */
bool save_toggle(u16 id);                               /* FALSE: no room */
void save_remove(u16 index);
#endif
