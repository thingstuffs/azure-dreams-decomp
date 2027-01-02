# Kraken casts a spell, recoils from a hit and is defeated

3 routines (0xED6FC8..0xED7CB4 of the container) stand in one source file. Not proven, inferred from the switch tables (7 entries of dungeon/func_80EB6FC8 at 0x80170838; 5 entries of dungeon/func_80EB79FC at 0x80170858): they lie in the order of the routines, and one zero word stands between each table and the next. The compiler aligns a table to 8 bytes within one file, and the linkers that were tried set the next object on a multiple of 4, so the word points to one file for both tables. The routines from the first switch to the last are then of that file.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc.
