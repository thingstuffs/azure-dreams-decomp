# Keeps a moving collider inside the sampled bounds, on X and on Y

4 routines (0x11B34..0x11CBC of the container) stand in one source file. Not proven, inferred: the routines stand side by side on the disc, and those that others call are called only from near by (call locality: town/func_80091BF0, town/func_80091C6C).

The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
