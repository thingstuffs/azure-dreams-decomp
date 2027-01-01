# Sled, the fire spell that runs along the ground

2 routines (0x1846804..0x1847294 of the container) of one selector bank. The bank 0x1846800..0x184C800 is loaded as one unit, and its first word points to update_sled_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_sled_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 4 bytes of the bank belong to the file as well: the entry pointer `sled_entry`. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
