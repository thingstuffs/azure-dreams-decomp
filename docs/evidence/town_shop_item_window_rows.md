# The item rows of the shop window: icon, name, price and an item's own values

4 routines (0x336B8..0x33A28 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that others call are called only from near by (call locality: town/func_800B36B8, town/func_800B37D0, town/func_800B3834).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
