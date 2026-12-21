#include "common.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop/object.h"
#include "town/data.h"
#include "town/shop/display_preset_data.h"
#include "engine/effect.h"

struct ObjectNodeHeader;

/* Ease two objects toward preset coordinates and shades, then pass them in coordinate order. */
void ease_paired_objects_to_presets(ItemMenuInputObject *pair_state)
{
    s32 coords[2];
    s32 item_index;
    s32 coord_offset;
    s32 delta;
    u8 preset_index;
    u8 old_shade;
    s32 current_coord;
    s16 next_coord;
    s16 second_index;
    u8 *preset_table;
    u8 *shade_table;
    ObjectNodeHeader **item_entry;
    ItemMenuDisplayLinks *visual_holder;
    ItemMenuDisplayBlock *visual_data;
    ItemMenuDisplayBlock *shade_data;

    item_index = 0;
    preset_table = shop_display_presets;
    shade_table = shop_display_shade_presets;
    coord_offset = item_index;
    item_entry = pair_state->menus;
    do {
        s32 loaded_coord;

        visual_holder = (ItemMenuDisplayLinks *)(*item_entry)->sprite;
        preset_index = (preset_table + (pair_state->preset * 2))[item_index];
        visual_data = visual_holder->display;
        loaded_coord = visual_data->depth;
        current_coord = loaded_coord;
        delta = (preset_index * 0x28) + 0x200;
        delta -= loaded_coord;
        if (preset_index != 0) {
            delta++;
        }
        next_coord = (s16) (current_coord + (delta >> 1));
        visual_data->depth = next_coord;
        second_index = 1;
        *((s32 *) (((u8 *) coords) + coord_offset)) = visual_holder->display->depth;
        visual_data = visual_holder->display;
        preset_index = (preset_table + (pair_state->preset * 2))[item_index];
        old_shade = (u8)visual_data->packed_color;
        delta = shade_table[preset_index * 4] - old_shade;
        if (preset_index == 0) {
            delta++;
        }
        /* BYTES: Updating the color with a word mask changes the shade store (B20-204a). */
        ((u8 *)&visual_data->packed_color)[0] = old_shade + (delta >> 1);
        coord_offset += 4;
        ((u8 *)&visual_holder->display->packed_color)[second_index] =
            (u8)visual_holder->display->packed_color;
        shade_data = visual_holder->display;
        /* BYTES: Updating the color with a word mask changes the shade store (B20-206a). */
        ((u8 *)&shade_data->packed_color)[2] = (u8)shade_data->packed_color;
        item_entry++;
        item_index++;
    } while (item_index < 2);
    if (coords[0] > coords[second_index]) {
        link_typed_list_node(pair_state->menus[ITEM_MOVE_MENU_SOURCE], pair_state->menus[ITEM_MOVE_MENU_ITEMS]);
    } else {
        link_typed_list_node(pair_state->menus[ITEM_MOVE_MENU_ITEMS], pair_state->menus[ITEM_MOVE_MENU_SOURCE]);
    }
}
