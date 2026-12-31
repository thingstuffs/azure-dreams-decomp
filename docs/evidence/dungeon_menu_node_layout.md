# Layout of the dungeon menu: places it, and sets up and links its nine display nodes

3 routines (0xF7328..0xF74DC of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that others call are called only from near by (call locality: dungeon/func_800D7328, dungeon/func_800D7364).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
