# LeSleep, the water spell that tries to put its target to sleep

8 routines (0x191284C..0x1914170 of the container) of one selector bank. The bank 0x1912800..0x1918800 is loaded as one unit, and its first word points to update_lesleep_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_lesleep_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 76 bytes of the bank belong to the file as well: the entry pointer `lesleep_entry`, the eight steps that the routine of the spell copies into its array, a zero word that aligns the table, and the table that the compiler makes for the switch of update_lesleep_spell. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
