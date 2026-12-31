# Input for moving and sorting items between the carried and the stored list, and the move itself

3 routines (0x34CA0..0x350D4 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that others call are called only from near by (call locality: town/func_800B4CA0, town/func_800B4E78).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
