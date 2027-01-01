# Lifting, carrying and putting down an object

3 routines (0xA9368..0xAA118 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that only this file calls are dungeon/func_80089F8C (call locality).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
