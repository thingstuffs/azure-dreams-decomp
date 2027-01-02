# The two ways in which a value popup above an actor bounces and leaves: it fades out, or it shrinks

2 routines (0xCEE80..0xCF51C of the container) stand in one source file. Not proven, inferred from the switch tables (5 entries of dungeon/func_800AEE80 at 0x800892CC; 5 entries of dungeon/func_800AF1AC at 0x800892E4): they lie in the order of the routines, and one zero word stands between each table and the next. The compiler aligns a table to 8 bytes within one file, and the linkers that were tried set the next object on a multiple of 4, so the word points to one file for both tables. The routines from the first switch to the last are then of that file.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
