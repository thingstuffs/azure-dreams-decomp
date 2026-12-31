# Acid Rain, the water spell that rusts metal weapons and shields

5 routines (0x1954804..0x19551D0 of the container) of one selector bank. The bank 0x1954800..0x195A800 is loaded as one unit, and its first word points to update_acid_rain_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_acid_rain_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 4 bytes of the bank belong to the file as well: the entry pointer `acid_rain_entry`. It keeps its own row, `dungeon/D_81934800`.
