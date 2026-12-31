# Draws sprite parts as textured quads, for one node and for every node linked behind it

2 routines (0xEB014..0xEB680 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that others call are called only from near by (call locality: dungeon/func_800CB068).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
