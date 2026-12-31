# Marks and unmarks shop entries, sums the prices of the marked ones and tells the script whether there is a total

3 routines (0x30098..0x301B4 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that others call are called only from near by (call locality: town/func_800B0098, town/func_800B00C8).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
