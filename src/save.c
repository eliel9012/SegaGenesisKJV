#include "save.h"
#include "bible.h"

u16 save_last = 0xFFFF, save_marks[MARKS], save_count;

#define WORDS (3 + MARKS)

static u16 checksum(const u16 *w)
{
    u16 s = 0x4231 + VERSES;                            /* the two languages number verses differently */
    for (u16 i = 0; i < WORDS; i++) s = ((s << 3) | (s >> 13)) + w[i];
    return s;
}

/* the ROM above 2 MB disappears while the battery RAM is on: no interrupts, no text, no pictures */
void save_load(void)
{
    u16 w[WORDS + 1];

    SYS_disableInts();
    SRAM_enableRO();
    for (u16 i = 0; i <= WORDS; i++) w[i] = SRAM_readByte(i * 2) << 8 | SRAM_readByte(i * 2 + 1);
    SRAM_disable();
    SYS_enableInts();
    if (w[0] != 0x4231 || w[WORDS] != checksum(w) || w[2] > MARKS || (w[1] >= VERSES && w[1] != 0xFFFF)) return;
    save_last = w[1];
    save_count = w[2];
    for (u16 i = 0; i < save_count; i++) save_marks[i] = w[3 + i];
}

void save_store(void)
{
    u16 w[WORDS + 1];

    memset(w, 0, sizeof w);
    w[0] = 0x4231;
    w[1] = save_last;
    w[2] = save_count;
    for (u16 i = 0; i < save_count; i++) w[3 + i] = save_marks[i];
    w[WORDS] = checksum(w);
    SYS_disableInts();
    SRAM_enable();
    for (u16 i = 0; i <= WORDS; i++) {
        SRAM_writeByte(i * 2, w[i] >> 8);
        SRAM_writeByte(i * 2 + 1, w[i]);
    }
    SRAM_disable();
    SYS_enableInts();
}

s16 save_find(u16 id)
{
    for (u16 i = 0; i < save_count; i++) if (save_marks[i] == id) return i;
    return -1;
}

void save_remove(u16 index)
{
    save_count--;
    for (u16 i = index; i < save_count; i++) save_marks[i] = save_marks[i + 1];
    save_store();
}

bool save_toggle(u16 id)
{
    const s16 at = save_find(id);
    u16 i;

    if (at >= 0) { save_remove(at); return TRUE; }
    if (save_count == MARKS) return FALSE;
    for (i = save_count; i && save_marks[i - 1] > id; i--) save_marks[i] = save_marks[i - 1];
    save_marks[i] = id;
    save_count++;
    save_store();
    return TRUE;
}
