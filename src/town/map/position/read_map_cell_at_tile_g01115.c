/* Read map cell at tile g01115. */
#include "slus/map_state.h"
#include "town/map/position/read_map_cell_at_tile_g01115.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/map/position.h"
#include "town/map.h"
#include "engine/movie.h"

/* Read the low 14 bits of the map entry at masked tile coordinates. */
s32 read_map_cell_at_tile(s16 tile_x, s16 tile_y) {
    GameWork *map_state;
    MapGrid *map_layout;
    u16 *cells;
    s16 cell_index;

    map_state = &g_game_work;
    map_layout = &map_state->map;
    cell_index = (map_layout->maskX & tile_x)
        + ((map_layout->maskY & tile_y) << map_layout->shiftX);
    cells = map_state->map.cells;
    return cells[cell_index] & TOWN_CELL_MODEL_MASK;
}

/* Read the map entry value at world coordinates converted to tiles. */
u16 read_map_cell_at_world_position(s16 world_x, s16 world_y) {
    return read_map_cell_at_tile(world_x / 0x40, world_y / 0x40) & 0xFFFF;
}

/* Store the low four bits of nibble at position index modulo nibble_count, two to a byte, even positions in the low
 * half. */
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
        write_wrapped_packed_nibble(find_shared_range_group(read_map_cell_at_tile(entry_index, lookup_key) & 0xFFFF), entry_index, 0x80, context);
    }
}

/* Pass the entry index and its 64-byte record to pack_map_row_nibbles. */
void pack_map_row_into_table(s32 entry_index) {
    pack_map_row_nibbles(entry_index, (entry_index << 6) + town_map_packed_pixels);
}

/*
 * Uploads the 32-by-128 pixel block at town_map_packed_pixels to VRAM (0x360, 0x100) only for SCENE_PLACE, map 19.
 */
void upload_packed_town_map(void) {
    if (map_runtime_state.scene_selector == SCENE_PLACE && map_runtime_state.map_index == 19) {
        upload_pixel_rectangle(0x360, 0x100, 0x20, 0x80, town_map_packed_pixels);
    }
}

/* Processes the current index, advances it, and marks completion at 128. */
void pack_next_map_row_and_retire_when_done(TownMapEntryProcessorBody *processor)
{
    pack_map_row_into_table(processor->row_index);
    processor->row_index++;
    if (processor->row_index >= 0x80) {
        NODE_HEADER(processor)->flags |= NODE_REMOVE;
        town_map_processor = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/*
 * Allocates an object node, selects pack_next_map_row_and_retire_when_done as its handler, and saves its cleared data area in
 * town_map_processor.
 */
void create_map_row_packing_task(void) {
    ObjectNodeHeader *node = allocate_flagged_object_node(0);
    if (node != NULL) {
        TownMapEntryProcessorBody *processor = NODE_BODY(node);

        node->update_callback = pack_next_map_row_and_retire_when_done;
        processor->row_index = 0;
        town_map_processor = processor;
    }
}
