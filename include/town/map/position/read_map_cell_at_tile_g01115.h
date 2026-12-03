#ifndef TOWN_MAP_POSITION_READ_MAP_CELL_AT_TILE_G01115_H
#define TOWN_MAP_POSITION_READ_MAP_CELL_AT_TILE_G01115_H
/* read map cell at tile g01115. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_8008E9D4, CL:town/func_8008EA64, CL:town/func_8008EAB4, CL:town/func_8008EB2C, PD:town/engine:800CFCA8, PD:town/engine:800FC428. */

#include "common.h"
#include "slus/town_map_selection_data.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "town/map/range_group_checks_g00652.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/map/position.h"

/* extern */
extern u8 town_map_packed_pixels[0x2000];
void upload_pixel_rectangle(s16, s16, s16, s16, const void *);
extern void *town_map_processor[];
extern s32 D_8008C304[];

/* Functions defined in this translation unit. */
s32 read_map_cell_at_world_position(s16 world_x, s16 world_y);
void pack_map_row_into_table(s32 entry_index);
void upload_town_movie_pixels(void);
void create_town_map_entry_processor(void);

#endif
