# Builds the null-terminated lists of CD reads for the town map

2 routines (0x3BD48..0x3C078 of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc and share their data.

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
