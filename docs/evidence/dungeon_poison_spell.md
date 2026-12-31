# Poison, the spell that poisons everyone around its target

8 routines (0x187C860..0x187DBCC of the container) of one selector bank. The bank 0x187C800..0x1882800 is loaded as one unit, and its first word points to update_poison_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_poison_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 96 bytes of the bank belong to the file as well: the entry pointer `poison_entry`, zero words that align the tables, and the tables that the compiler makes for the switches of draw_animated_shaded_lines and update_poison_spell. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
