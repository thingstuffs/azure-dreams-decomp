#include "common.h"
#include "town/shop/display_template_data.h"

/* Copy four commands and the shared terminator into a menu strip. */
void copy_display_template_blocks(SpritePartTexture *commands)
{
    ShopDisplayLongList *target = (ShopDisplayLongList *)commands;

    target->strip = D_800D16FC;
    target->end = shop_second_display_template;
}
