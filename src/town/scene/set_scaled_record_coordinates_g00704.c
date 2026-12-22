/* Set scaled record coordinates. */
#include "town/scene/set_scaled_record_coordinates_g00704.h"
#include "town/scene.h"
#include "shared/town_root.h"

/* Store coordinates scaled by 64 and offset by 0x220. */
void set_scaled_record_coordinates(s32 unused, s32 x, s32 y) {
    TownResourceContext *root = town_scene_root;

    root->position->x = (x << 6) + 0x220;
    root->position->y = (y << 6) + 0x220;
}

/* Stores (value + 1) * 16 through the global object's pointer at offset 0x1C. */
void set_scaled_pointer_value(s32 value)
{
    TownPositionState *value_ptr = town_scene_root->position;
    value_ptr->script_var_0 = (value + 1) * 0x10;
}

/* Set the position from coordinates scaled by 64 and the selected entry offsets. */
void set_position_from_tile_and_entry_offsets(s32 unused, u32 x, u32 y)
{
    TownResourceContext *root = town_scene_root;
    TownPositionState *dest;
    TownBuildingRecord **banks = root->banks;
    TownBuildingRecord *entry = &banks[0][root->entry_index];
    TownPositionState *position = root->position;
    s32 x_offset;
    s32 y_offset;

    x <<= 6;
    x_offset = (s16)entry->position_entry.origin_x;
    x_offset += 0x20;
    x += x_offset;
    position->x = x;
    dest = root->position;
    y <<= 6;
    y_offset = (s16)entry->position_entry.origin_y;
    y_offset += 0x20;
    y += y_offset;
    dest->y = y;
}

/* Stores two values scaled by 32 in the current record's auxiliary data. */
void set_position_from_half_tiles(s32 unused, s32 value_04, s32 value_08) {
    town_scene_root->position->x = (s32) (value_04 << 5);
    town_scene_root->position->y = (s32) (value_08 << 5);
}

/* Set position coordinates to the selected entry's offsets plus scaled x and y. */
void set_selected_entry_position(s32 unused, s32 x, s32 y)
{
    TownResourceContext *root = town_scene_root;
    TownBuildingRecord **banks = root->banks;
    TownBuildingRecord *entry = &banks[0][root->entry_index];
    TownPositionState *position = root->position;

    position->x = (x << 5) + (s16)entry->position_entry.origin_x;
    root->position->y = (y << 5) + (s16)entry->position_entry.origin_y;
}

/* Set destination coordinates from the tile center and scaled offsets. */
void set_tile_center_destination(s32 unused, s32 x_offset, s32 y_offset) {
    TownResourceContext *ctx;
    TownBuildingRecord **banks;
    TownBuildingRecord *tile;
    TownPositionState *x_dest;
    TownPositionState *y_dest;
    s32 tile_center_y;
    s32 tile_center_x;

    ctx = town_scene_root;
    banks = ctx->banks;
    tile = &banks[0][ctx->entry_index];
    x_dest = ctx->position;
    x_offset = (x_offset << 6) / 10;
    tile_center_x = (s16)tile->position_entry.origin_x;
    tile_center_x += 0x20;
    x_dest->x = x_offset + tile_center_x;

    y_dest = ctx->position;
    y_offset = (y_offset << 6) / 10;
    tile_center_y = (s16)tile->position_entry.origin_y;
    tile_center_y += 0x20;
    y_dest->y = y_offset + tile_center_y;
}

/* Scale and offset the two coordinates stored in the global destination. */
void set_scaled_destination_coordinates(s32 unused, s32 x, s32 y)
{
    TownResourceContext *base = town_scene_root;

    (void)unused;
    base->position->x = (x << 6) / 10 + 0x220;
    base->position->y = (y << 6) / 10 + 0x220;
}
