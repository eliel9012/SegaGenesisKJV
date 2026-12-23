#include <genesis.h>
#include "config.h"

#pragma GCC diagnostic ignored "-Wunterminated-string-initialization"
__attribute__((externally_visible))
const ROMHeader rom_header = {
    "SEGA MEGA DRIVE ",
    "(C)ELIEL 2026   ",
#ifdef LANG_PT
    "BIBLIA SAGRADA - ALMEIDA CORRIGIDA FIEL         ",
    "BIBLIA SAGRADA - ALMEIDA CORRIGIDA FIEL         ",
    "GM ACF00001-20",
#else
    "HOLY BIBLE - KING JAMES VERSION                 ",
    "HOLY BIBLE - KING JAMES VERSION                 ",
    "GM KJV00001-20",
#endif
    0x000,
    "J6              ",
    0x00000000,
    0x003FFFFF,
    0xE0FF0000,
    0xE0FFFFFF,
    /* bookmarks: 8-bit battery RAM on odd addresses. It shares 200000 with the ROM, switched by A130F1 */
    "RA",
    0xF820,
    0x00200000,
    0x0020FFFF,
    "            ",
    "                                        ",
    "JUE             "
};
