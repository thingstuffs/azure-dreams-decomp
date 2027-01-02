# The player as a frog: the hop to the next tile, and the attack

3 routines (0xB1A48..0xB2138 of the container) stand in one source file. Not proven, inferred from the switch tables (13 entries of dungeon/func_80091A48 at 0x80088B18; 5 entries of dungeon/func_80091D7C at 0x80088B50): they lie in the order of the routines, and one zero word stands between each table and the next. The compiler aligns a table to 8 bytes within one file, and the linkers that were tried set the next object on a multiple of 4, so the word points to one file for both tables. The routines from the first switch to the last are then of that file.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
