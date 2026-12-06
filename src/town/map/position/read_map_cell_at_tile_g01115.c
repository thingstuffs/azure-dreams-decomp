/* Read map cell at tile g01115.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_8008E9D4, CL:town/func_8008EA64, CL:town/func_8008EAB4, CL:town/func_8008EB2C, PD:town/engine:800CFCA8, PD:town/engine:800FC428.
 */
#include "slus/map_state.h"
#include "town/map/position/read_map_cell_at_tile_g01115.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/map/position.h"
#include "town/map.h"
#include "engine/movie.h"

/* Read the low 14 bits of the map entry at masked tile coordinates. */
s32 read_map_cell_at_tile(s32 tile_x, s32 tile_y) {
    GameWork *map_state;
    MapGrid *map_layout;
    u16 *cells;
    s16 cell_index;

    map_state = &g_game_work;
    map_layout = &map_state->map;
    cell_index = (s16)(((u16)map_layout->maskX & tile_x)
        + ((s16)((u16)map_layout->maskY & tile_y) << map_layout->shiftX));
    cells = map_state->map.cells;
    return cells[cell_index] & 0x3FFF;
}

/* Read the map entry value at world coordinates converted to tiles. */
s32 read_map_cell_at_world_position(s16 world_x, s16 world_y) {
    return read_map_cell_at_tile(world_x / 0x40, world_y / 0x40) & 0xFFFF;
}

/* Write a nibble into packed data at a wrapped index. */
void write_wrapped_packed_nibble(s32 nibble, s32 index, s32 nibble_count, u8 *packed_data)
{
    s32 wrapped_index;
    s32 packed_byte;

    wrapped_index = index % nibble_count;
    nibble &= 0xF;
    packed_data += wrapped_index / 2;

    if (!(wrapped_index & 1)) {
        packed_byte = (*packed_data & 0xF0) | nibble;
    } else {
        packed_byte = (*packed_data & 0xF) | (nibble << 4);
    }

    *packed_data = packed_byte;
}

/* Converts and processes all 128 entries for the given lookup key. */
void pack_map_row_nibbles(s32 lookup_key, void *context) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 0x80; entry_index++) {
        write_wrapped_packed_nibble(find_shared_range_group(read_map_cell_at_tile((s16)entry_index, (s16)lookup_key) & 0xFFFF), entry_index, 0x80, context);
    }
}

/* Pass the entry index and its 64-byte record to pack_map_row_nibbles. */
void pack_map_row_into_table(s32 entry_index) {
    pack_map_row_nibbles(entry_index, (entry_index << 6) + town_map_packed_pixels);
}

/*
 * Uploads the 32-by-128 pixel block at town_map_packed_pixels to VRAM (0x360, 0x100) only for scene 12, map 19.
 */
void upload_town_movie_pixels(void) {
    if (map_runtime_state.scene_selector == 12 && map_runtime_state.map_index == 19) {
        upload_pixel_rectangle(0x360, 0x100, 0x20, 0x80, town_map_packed_pixels);
    }
}

/* Processes the current index, advances it, and marks completion at 128. */
void advance_index_and_mark_completion(TownMapEntryProcessorBody *processor)
{
    s32 nextIndex;

    pack_map_row_into_table(processor->current_index);
    nextIndex = processor->current_index + 1;
    processor->current_index = nextIndex;
    if (nextIndex >= 0x80) {
        NODE_HEADER(processor)->flags |= 0x8000;
        town_map_processor[0] = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/*
 * Allocates an object node, selects D_8008C304 as its handler, and saves its cleared data area in
 * town_map_processor.
 */
void create_town_map_entry_processor(void)
{
    ObjectNodeHeader *node = allocate_flagged_object_node(0);

    if (node != 0) {
        TownMapEntryProcessorBody *processor = NODE_BODY(node);

        node->update_callback = D_8008C304;
        processor->current_index = 0;
        town_map_processor[0] = processor;
    }
}
