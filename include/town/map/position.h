#ifndef TOWN_MAP_POSITION_H
#define TOWN_MAP_POSITION_H
/* Prototypes of the functions defined in src/town/map/position/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

struct ObjectPosition;
struct TownProbeSample;
struct TownObjectRecord;

typedef struct TownMapEntryProcessorBody {
    /* 0x00 */ s32 current_index;
} TownMapEntryProcessorBody;

/* apply_building_tile_entry.c */
void apply_building_tile_entry(s16 x, s16 y, u8 entry_index);

/* copy_building_tiles_at_position.c */
void copy_building_tiles_at_position(s16 x, s16 y, u16 *src_tiles);

/* init_view_reference_entity.c */
void init_view_reference_entity(void);

/* spawn_paired_radial_effects.c */
void spawn_paired_radial_effects(struct TownObjectRecord *unused_owner, struct ObjectPosition *position);

struct IntVector3;
s16 evaluate_summed_position_minus_y_offset(struct IntVector3 *position, struct TownProbeSample *offsets, s32 offset_index);

/* query_offset_position_minus_x.c */
s16 query_offset_position_minus_x(struct TownProbeSample *vector, struct TownProbeSample *entries, s32 entry_index);

/* read_map_cell_at_tile_g01115.c */
s32 read_map_cell_at_tile(s32 tile_x, s32 tile_y);
s32 read_map_cell_at_world_position(s16 world_x, s16 world_y);
void write_wrapped_packed_nibble(s32 nibble, s32 index, s32 nibble_count, u8 *packed_data);
void pack_map_row_nibbles(s32 lookup_key, void *context);
void pack_map_row_into_table(s32 entry_index);
void upload_town_movie_pixels(void);
void advance_index_and_mark_completion(TownMapEntryProcessorBody *processor);
void create_town_map_entry_processor(void);

/* write_map_mod_square.c */
void write_map_mod_square(s16 top_left, s16 top_right, s16 bottom_left, s16 bottom_right, struct ObjectPosition *pos);


#endif
