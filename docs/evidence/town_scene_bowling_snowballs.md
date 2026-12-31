# The snowball place (sbs12): its setup, the best score and the counter that switches a script flag

3 routines (0x4F9100..0x4F91F8 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and data that nothing else uses is used by them (private data: 0x800175B4).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
