#include "common.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop/object.h"
#include "town/data.h"
#include "town/shop/display_preset_data.h"
#include "engine/effect.h"

struct ObjectNodeHeader;

/* Ease the two menus toward their preset depths and shades, then link them in increasing depth order with the item
 * menu first on ties. */
void ease_paired_objects_to_presets(ItemMenuInputObject *pair_state)
{
    s32 depths[2];
    s32 index;
    s32 delta;
    s32 depth;
    s32 depth_offset;
    u8 preset;
    u8 shade;
    ItemMenuDisplayLinks *links;
    u8 (*presets)[2];
    SpriteColor *shades;

    index = 0;
    presets = item_move_menu_order_presets;
    shades = item_move_menu_shade_presets;
    depth_offset = index;
    for (; index < 2; index++) {
        links = (ItemMenuDisplayLinks *)pair_state->menus[index]->sprite;
        preset = presets[pair_state->preset][index];
        depth = links->display->depth;
        delta = preset * 0x28 + 0x200;
        delta -= depth;
        if (preset != 0) {
            delta++;
        }
        links->display->depth = depth + (delta >> 1);
        /* BYTES: Indexing the depths changes the offset kept across the loop. */
        *(s32 *)((u8 *)depths + depth_offset) = links->display->depth;
        preset = presets[pair_state->preset][index];
        shade = links->display->color.c.r;
        delta = shades[preset].c.r - shade;
        if (preset == 0) {
            delta++;
        }
        links->display->color.c.r = shade + (delta >> 1);
        links->display->color.c.g = links->display->color.c.r;
        depth_offset += sizeof(depths[0]);
        links->display->color.c.b = links->display->color.c.r;
    }
    if (depths[0] > depths[1]) {
        link_typed_list_node(pair_state->menus[ITEM_MOVE_MENU_STORAGE], pair_state->menus[ITEM_MOVE_MENU_ITEMS]);
    } else {
        link_typed_list_node(pair_state->menus[ITEM_MOVE_MENU_ITEMS], pair_state->menus[ITEM_MOVE_MENU_STORAGE]);
    }
}
