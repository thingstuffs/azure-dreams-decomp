# Deorock, the spell that puts a Wall of Storm ahead of the player

5 routines (0x18BE820..0x18BF478 of the container) of one selector bank. The bank 0x18BE800..0x18C4800 is loaded as one unit, and its first word points to update_deorock_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_deorock_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 32 bytes of the bank belong to the file as well: the entry pointer `deorock_entry`, a zero word that aligns the table, and the table that the compiler makes for the switch of update_deorock_spell. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
