# memory.c of the development card screen: opens and closes the card chooser

2 routines (0x2713FC..0x27155C of the container) of one original source file. Both routines load the file name (0x80400894) and the assert text (0x8040086C) of the image; the compiler shares an unnamed literal only inside one translation unit, and the file name reads memory.c.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
