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


/* Functions defined in this translation unit. */



struct GameWork;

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
typedef struct {
    u16 texture_page;
    u16 palette;
    u8 texture_u;
    u8 texture_v;
} Event6;

typedef struct {
    s32 value[4];
} TownFourWords;

extern TownFourWords D_800895F0;
extern Event6 D_800D1910[];

#endif
