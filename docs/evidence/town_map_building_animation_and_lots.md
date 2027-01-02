# The buildings of the town map: their moving textures and palettes, and the lots that they stand on

8 routines (0x3A42C..0x3AE88 of the container) stand in one source file. Not proven, inferred from the switch tables (21 entries of town/func_800BA42C at 0x80089348; 21 entries of town/func_800BA718 at 0x800893A0; 21 entries of town/func_800BA82C at 0x800893F8; 16 entries of town/func_800BAC7C at 0x80089450): they lie in the order of the routines, and one zero word stands between each table and the next. The compiler aligns a table to 8 bytes within one file, and the linkers that were tried set the next object on a multiple of 4, so the word points to one file for both tables. The routines from the first switch to the last are then of that file.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
