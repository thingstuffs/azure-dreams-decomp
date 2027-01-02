# The props of the Yorozu shop on the town map: places them, and moves the one that strikes poses

2 routines (0x40AB4..0x41320 of the container) stand in one source file. Not proven, inferred from the switch tables (97 entries of town/func_800C0AB4 at 0x800896A8; 31 entries of town/func_800C0D74 at 0x80089830): they lie in the order of the routines, and one zero word stands between each table and the next. The compiler aligns a table to 8 bytes within one file, and the linkers that were tried set the next object on a multiple of 4, so the word points to one file for both tables. The routines from the first switch to the last are then of that file.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
