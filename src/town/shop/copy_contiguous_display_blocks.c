#include "town/shop/storage_command_display_setup.h"
#include "town/shop/display_template_data.h"

/* Supply the first menu strip and its terminating command. */
void copy_contiguous_display_blocks(ShopDisplayShortList *list) {
    list->strip = shop_short_strip_sprite_commands;
    list->end = shop_strip_end_template;
}
