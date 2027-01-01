# The bounds and blocking rectangles of the town player's movement: setting them up and holding a position to them

8 routines (0x19330..0x1990C of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that only this file calls are town/func_80099330, town/func_800993F0, town/func_800994DC, town/func_800995F8, town/func_800996A8, town/func_8009973C (call locality).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
