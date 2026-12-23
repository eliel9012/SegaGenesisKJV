#include "config.h"
/* everything the program reads in place: pictures (tools/gen_pictures.py) and text (tools/gen_text.py) */
    .section .rodata_bin,"a"
    .macro bin name, file
    .balign 2
    .global \name
\name:
    .incbin "\file"
    .endm
#ifdef LANG_PT
    bin lex_bin, "res/text-pt/lex.bin"
    bin verses_bin, "res/text-pt/verses.bin"
    bin chap_bin, "res/text-pt/chap.bin"
    bin words_bin, "res/text-pt/words.bin"
    bin post_bin, "res/text-pt/post.bin"
    bin pic_t_67, "res/pics/cover-pt.t"
    bin pic_m_67, "res/pics/cover-pt.m"
#else
    bin lex_bin, "res/text-en/lex.bin"
    bin verses_bin, "res/text-en/verses.bin"
    bin chap_bin, "res/text-en/chap.bin"
    bin words_bin, "res/text-en/words.bin"
    bin post_bin, "res/text-en/post.bin"
    bin pic_t_67, "res/pics/cover-en.t"
    bin pic_m_67, "res/pics/cover-en.m"
#endif
    .altmacro
    .macro pic n
    bin pic_t_\n, "res/pics/\n\().t"
    bin pic_m_\n, "res/pics/\n\().m"
    .endm
    .noaltmacro
    .irp n, 00,01,02,03,04,05,06,07,08,09,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33
    pic \n
    .endr
    .irp n, 34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66
    pic \n
    .endr
    .balign 4
    .global pic_table
pic_table:
    .irp n, 00,01,02,03,04,05,06,07,08,09,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33
    .long pic_t_\n, pic_m_\n
    .endr
    .irp n, 34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67
    .long pic_t_\n, pic_m_\n
    .endr
