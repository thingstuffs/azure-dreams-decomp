# Dark Wave, the spell that gives its target a damage guard

11 routines (0x194286C..0x1944338 of the container) of one selector bank. The bank 0x1942800..0x1948800 is loaded as one unit, and its first word points to update_dark_wave_spell; one file for each bank (decisions 37 and 38). The boundary of the original file is not observable.

Every routine except update_dark_wave_spell is used in this file only. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.

The 20 bytes of the table that the compiler makes for the switch of update_dark_wave_spell, directly in front of the code, belong to the file as well; the row of the first routine starts there. The 88 bytes before them stay data of the disc: the entry pointer, the direction table, a message of the game and a zero word. The file holds no text of the game, so it reads the message and the table by name. The direction table can move into the file when its bytes get a row apart from the message.
