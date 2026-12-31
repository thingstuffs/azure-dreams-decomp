# The status panel of the player and of a monster

16 routines (0x37B94..0x388D0 of the container) of one original source file. Nine literals from 0x800892C0 to 0x80089340 are each used by two or more routines of 0x37B94..0x388D0; gcc 2.7.2 shares an unnamed literal only inside one translation unit, so every routine between the first and the last user is of one file.

The file takes in the former modules town_shop_stat_display and town_shop_stat_panel and three files of one routine. The routines stand in the order of the disc. The joined file compiles to the bytes and relocations of the former files, one after the other, and to the bytes of the disc. The literals are still imports by name (decision 72(f) is open here).
