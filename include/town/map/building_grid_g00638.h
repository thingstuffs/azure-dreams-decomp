#ifndef TOWN_MAP_BUILDING_GRID_G00638_H
#define TOWN_MAP_BUILDING_GRID_G00638_H
/* Building grid. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B9C24, CL:town/func_800B9C70, CL:town/func_800B9C90. */

#include "common.h"
#include "m2c_compat.h"
#include "town/map/variant_data.h"

/* Image IDs used by the building grid exceed four; the full table bound is unknown. */
extern u16 *D_800D1868[];
/* 128-by-128 tile IDs shared by the town map and building grid. */
extern u16 town_tile_grid[];

void initialize_building_region_resources(void);

/* Functions defined in this translation unit. */
void clear_building_grid(s16 *grid);
void update_active_building_entries(void);
void clear_and_initialize_building_grid(void *grid);


void initialize_building_scene_objects(void *draw_param);

struct GameWork;
void no_op_building_callback(struct GameWork *work, s32 size, s32 limit);

extern u16 D_80126494[];
extern u16 D_8012669C[];
extern u16 D_80126884[];
extern u16 D_80126A6C[];
extern u16 D_80126C54[];
extern u16 D_80126E3C[];
extern u16 D_80127024[];
extern u16 D_80127FA8[];
extern u8 D_800133A6;
extern u8 D_800133BA;
extern u8 D_800133C8;
extern u8 D_800133E6;
#endif
