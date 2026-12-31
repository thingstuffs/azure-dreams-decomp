# The town player: sets up its scene and its probe buffers, and updates movement, camera rotation and facing animations

14 routines (0x127FC..0x13314 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that others call are called only from near by (call locality: town/func_800927FC, town/func_80092868, town/func_80093240, town/func_800932A4).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
