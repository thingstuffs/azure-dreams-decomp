# What lies on the player's tile: the hidden trap and the ground item

3 routines (0xAF774..0xAFD80 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that only this file calls are dungeon/func_8008FD04 (call locality).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
