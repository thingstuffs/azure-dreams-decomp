#include "town/data.h"
#include "common.h"
#include "town/shop/display_template_data.h"
#include "town/shop/storage_command_display_setup.h"

/* Copy four commands and the shared terminator into a menu strip. */
void copy_display_template_blocks(ShopDisplayLongList *list) {
    list->strip = shop_long_strip_sprite_commands;
    list->end = shop_strip_end_template;
}
