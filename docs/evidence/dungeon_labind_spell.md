# LaBind, the spell that tries to paralyze a wind target

4 routines (0x18FA820..0x18FB9A8 of the container) of one selector bank. The bank 0x18FA800..0x1900800 is loaded as one unit, and its first word points to update_labind_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_labind_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 32 bytes of the bank belong to the file as well: the entry pointer `labind_entry`, a zero word that aligns the table, and the table that the compiler makes for the switch of update_labind_spell. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
