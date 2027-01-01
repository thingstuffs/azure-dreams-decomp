# The input of the player who is a frog, and the wait that it starts

2 routines (0xB0C24..0xB12F4 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that only this file calls are dungeon/func_80091258 (call locality).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
