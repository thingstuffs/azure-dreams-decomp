# Snow Wave, the water spell that hits the first target ahead

15 routines (0x1996850..0x1998980 of the container) of one selector bank. The bank 0x1996800..0x199C800 is loaded as one unit, and its first word points to update_snow_wave_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_snow_wave_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The first 80 bytes of the bank belong to the file as well: the entry pointer `snow_wave_entry`, zero words that align the tables, and the tables that the compiler makes for the switches of update_rotating_spell_vertex_strip, update_timed_movement_sequence and update_snow_wave_spell. The row of the first routine starts at the bank for that reason, as in the other spells of one file.
