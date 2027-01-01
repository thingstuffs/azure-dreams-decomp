/* Set script positions in tiles, half tiles or tenths of a tile and store (step + 1) times 16 in variable 0. */
#include "town/scene/common/scene_position_and_destination_setters.h"
#include "town/scene.h"
#include "shared/town_root.h"

/* Store coordinates scaled by 64 and offset by 0x220. */
void set_scaled_record_coordinates(s32 unused, s32 x, s32 y) {
    TownResourceContext *root = town_scene_root;

    root->position->variables[TOWN_VAR_X] = (x << 6) + 0x220;
    root->position->variables[TOWN_VAR_Y] = (y << 6) + 0x220;
}

/* Stores (value + 1) * 16 in script variable 0. */
void set_scene_var_zero_from_step(s32 value) {
    ScriptVariableBlock *position = town_scene_root->position;
    position->variables[0] = (value + 1) * 0x10;
}

/* Sets the position to the center of tile (x, y), counted from the current building's origin. */
void set_position_from_tile_and_entry_offsets(s32 unused, u32 x, u32 y) {
    TownResourceContext *root = town_scene_root;
    ScriptVariableBlock *dest;
    TownBuildingRecord **banks = root->banks;
    TownBuildingRecord *entry = &banks[0][root->entry_index];
    ScriptVariableBlock *position = root->position;
    s32 x_offset;
    s32 y_offset;

    x <<= 6;
    x_offset = (s16)entry->position_entry.origin_x + 32;
    position->variables[TOWN_VAR_X] = x + x_offset;
    dest = root->position;
    y <<= 6;
    y_offset = (s16)entry->position_entry.origin_y + 32;
    dest->variables[TOWN_VAR_Y] = y + y_offset;
}

/* Sets the town position to the given half-tile coordinates: x and y times 32. */
void set_position_from_half_tiles(s32 unused, s32 half_tile_x, s32 half_tile_y) {
    town_scene_root->position->variables[TOWN_VAR_X] = half_tile_x << 5;
    town_scene_root->position->variables[TOWN_VAR_Y] = half_tile_y << 5;
}

/* Sets the script position to the building's origin plus 32 units for each x and y. */
void set_scene_xy_from_building_origin(s32 unused, s32 x, s32 y) {
    TownResourceContext *root = town_scene_root;
    TownBuildingRecord **banks = root->banks;
    TownBuildingRecord *entry = &banks[0][root->entry_index];
    ScriptVariableBlock *position = root->position;

    position->variables[TOWN_VAR_X] = (x << 5) + (s16)entry->position_entry.origin_x;
    root->position->variables[TOWN_VAR_Y] = (y << 5) + (s16)entry->position_entry.origin_y;
}

/* Set destination coordinates from the tile center and scaled offsets. */
void set_tile_center_destination(s32 unused, s32 x_offset, s32 y_offset) {
    TownResourceContext *ctx;
    TownBuildingRecord **banks;
    TownBuildingRecord *building;
    ScriptVariableBlock *x_dest;
    ScriptVariableBlock *y_dest;
    s32 tile_center_y;
    s32 tile_center_x;

    ctx = town_scene_root;
    banks = ctx->banks;
    building = &banks[0][ctx->entry_index];
    x_dest = ctx->position;
    x_offset = (x_offset << 6) / 10;
    tile_center_x = (s16)building->position_entry.origin_x + 32;
    x_dest->variables[TOWN_VAR_X] = x_offset + tile_center_x;

    y_dest = ctx->position;
    y_offset = (y_offset << 6) / 10;
    tile_center_y = (s16)building->position_entry.origin_y + 32;
    y_dest->variables[TOWN_VAR_Y] = y_offset + tile_center_y;
}

/* Sets the town position's X and Y to the two arguments times 64/10, plus 544. */
void set_scaled_destination_coordinates(s32 unused, s32 x, s32 y) {
    TownResourceContext *base = town_scene_root;

    (void)unused;
    base->position->variables[TOWN_VAR_X] = (x << 6) / 10 + 0x220;
    base->position->variables[TOWN_VAR_Y] = (y << 6) / 10 + 0x220;
}
