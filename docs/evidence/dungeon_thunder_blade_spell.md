# Thunder Blade, the spell of the arc that flies to the player

5 routines (0x19BA81C..0x19BB264 of the container) of one selector bank. The bank 0x19BA800..0x19C0800 is loaded as one unit, and its first word points to update_thunder_blade_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_thunder_blade_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 28 bytes of the bank belong to the file as well: the entry pointer `thunder_blade_entry`, a zero word that aligns the table, and the table that the compiler makes for the switch of update_thunder_blade_spell. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
