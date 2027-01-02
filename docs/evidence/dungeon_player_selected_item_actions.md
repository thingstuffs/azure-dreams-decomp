# What the player does with the item that was selected: use it, or recall or summon the familiar that it holds

4 routines (0xAFDD8..0xB0670 of the container) stand in one source file. Not proven, inferred from the switch tables (21 entries of dungeon/func_8008FDD8 at 0x80088AA0; 7 entries of dungeon/func_800902B0 at 0x80088AF8): they lie in the order of the routines, and one zero word stands between each table and the next. The compiler aligns a table to 8 bytes within one file, and the linkers that were tried set the next object on a multiple of 4, so the word points to one file for both tables. The routines from the first switch to the last are then of that file.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
