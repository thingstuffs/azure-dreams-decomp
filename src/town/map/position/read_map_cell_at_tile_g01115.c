/* Read town cells, pack their range groups two per byte and upload the packed map. */
#include "slus/map_state.h"
#include "town/map/town_map_image_packing.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/level/movement_limits.h"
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
    cell_index = (map_layout->maskX & tile_x) + ((map_layout->maskY & tile_y) << map_layout->shiftX);
    cells = map_state->map.cells;
    return cells[cell_index] & TOWN_CELL_MODEL_MASK;
}

/* Read the map entry value at world coordinates converted to tiles. */
u16 read_map_cell_at_world_position(s16 world_x, s16 world_y) {
    return read_map_cell_at_tile(world_x / TILE_SIZE, world_y / TILE_SIZE) & 0xFFFF;
}

/* Two map pixels stand in one byte, the even one in the low half. */
enum MapPixelBits {
    /* Even pixel positions write the low half of the byte and odd positions write the high half */
    MAP_PIXEL_PARITY_MASK = 1,
    MAP_PIXELS_PER_BYTE = 2, /* Two adjacent map pixels share a byte, so a row of 128 pixels occupies 64 bytes */
    MAP_PIXEL_HIGH_SHIFT = 4, /* Shift the new four-bit pixel into the high half of the byte for an odd position */
    /* Limit the new pixel to four bits and preserve the low pixel when writing an odd position */
    MAP_PIXEL_LOW_MASK = 0xF,
    /* Preserve the high pixel when writing an even position in the low half of the byte */
    MAP_PIXEL_HIGH_MASK = 0xF0,
};

/* Store the low four bits of nibble at position index modulo nibble_count, two to a byte, even positions in the low
 * half. */
void write_wrapped_packed_nibble(s32 nibble, s32 index, s32 nibble_count, u8 *packed_data) {
    s32 wrapped_index;
    s32 packed_byte;

    wrapped_index = index % nibble_count;
    nibble &= MAP_PIXEL_LOW_MASK;
    packed_data += wrapped_index / MAP_PIXELS_PER_BYTE;

    if (!(wrapped_index & MAP_PIXEL_PARITY_MASK)) {
        packed_byte = (*packed_data & MAP_PIXEL_HIGH_MASK) | nibble;
    } else {
        packed_byte = (*packed_data & MAP_PIXEL_LOW_MASK) | (nibble << MAP_PIXEL_HIGH_SHIFT);
    }

    *packed_data = packed_byte;
}

/* Packs the group numbers of the 128 cells of one map row, two to a byte. */
void pack_map_row_nibbles(s32 tile_y, u8 *packed_row) {
    s32 entry_index;

    for (entry_index = 0; entry_index < MAP_PACKED_WIDTH; entry_index++) {
        write_wrapped_packed_nibble(find_shared_range_group(read_map_cell_at_tile(entry_index, tile_y) & 0xFFFF),
                                    entry_index, MAP_PACKED_WIDTH, packed_row);
    }
}

/* Pass the entry index and its 64-byte record to pack_map_row_nibbles. */
void pack_map_row_into_table(s32 entry_index) {
    pack_map_row_nibbles(entry_index, (entry_index << MAP_PACKED_ROW_SHIFT) + town_map_packed_pixels);
}

/* Uploads town_map_packed_pixels to VRAM (864, 256), 32 words by 128 lines, only for SCENE_PLACE, map 19.
 */
void upload_packed_town_map(void) {
    if (map_runtime_state.scene_selector == SCENE_PLACE && map_runtime_state.map_index == 19) {
        upload_pixel_rectangle(864, 256, MAP_PACKED_ROW_WORDS, MAP_PACKED_ROWS, town_map_packed_pixels);
    }
}

/* Packs one row of 128 town map cells (pack_map_row_into_table); after the last row clears town_map_processor and
 * removes the task. */
void pack_next_map_row_and_retire_when_done(TownMapEntryProcessorBody *processor) {
    pack_map_row_into_table(processor->row_index);
    processor->row_index++;
    if (processor->row_index >= MAP_PACKED_ROWS) {
        NODE_HEADER(processor)->flags |= NODE_REMOVE;
        town_map_processor = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Starts the task that packs the town map, one row per update, from row 0.
 */
void create_map_row_packing_task(void) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);
    if (node != NULL) {
        TownMapEntryProcessorBody *processor = NODE_BODY(node);

        node->update_callback = pack_next_map_row_and_retire_when_done;
        processor->row_index = 0;
        town_map_processor = processor;
    }
}
