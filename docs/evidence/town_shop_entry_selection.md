# Marks shop entries, sums their prices, checks the carrying limit and confirms the selection

7 routines (0x30098..0x303A4 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that only this file calls are town/func_800B0098, town/func_800B00C8, town/func_800B01B4, town/func_800B0208, town/func_800B023C (call locality).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
