#include "town/data.h"
#include "common.h"
#include "town/shop/display_template_data.h"
#include "town/person/entity_display_owner_g00624.h"

/* Copy four commands and the shared terminator into a menu strip. */
void copy_display_template_blocks(SpritePartTexture *commands)
{
    ShopDisplayLongList *target = (ShopDisplayLongList *)commands;

    target->strip = shop_long_strip_sprite_commands;
    target->end = shop_second_display_template;
}
