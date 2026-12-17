#include "town/person/entity_display_owner_g00624.h"
#include "town/shop/display_template_data.h"

/* Supply the first menu strip and its terminating command. */
void copy_contiguous_display_blocks(SpritePartTexture *commands) {
    ShopDisplayShortList *dst = (ShopDisplayShortList *)commands;

    dst->strip = shop_short_strip_sprite_commands;
    dst->end = shop_second_display_template;
}
