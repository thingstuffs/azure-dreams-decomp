# DeAheal, the fire spell that heals its target

10 routines (0x18C4828..0x18C5A14 of the container) of one selector bank. The bank 0x18C4800..0x18CA800 is loaded as one unit, and its first word points to update_deaheal_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_deaheal_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 40 bytes of the bank belong to the file as well: the entry pointer `deaheal_entry`, a zero word that aligns the table, and the table that the compiler makes for the switch of update_deaheal_spell. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
