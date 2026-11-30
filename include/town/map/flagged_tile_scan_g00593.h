#ifndef TOWN_MAP_FLAGGED_TILE_SCAN_G00593_H
#define TOWN_MAP_FLAGGED_TILE_SCAN_G00593_H
/* Flagged tile scan shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AE700, CL:town/func_800AE78C, CL:town/func_800AEA50, CL:town/func_800AEC1C. */

#include "common.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"

typedef struct {
    u8 a;
    u8 b;
    u8 pad2;
    u8 pad3;
} S_80081508;

typedef struct {
    s32 map_base;
    u8 pad04[0x10];
    s16 x_shift;
    s16 y_shift;
} GridInfo;

typedef struct {
    u8 *field0;
    u8 unk04[0x10];
    s16 field14;
    s16 field16;
} Config;

#include "engine/effect.h"
/* One 24-byte access prefix of the 32-byte GameWork.map subobject.
 * This alias has no repeated GridInfo records. */
extern GridInfo scene_geometry;

extern S_80081508 *tile_coordinate_records[3];

/* Functions defined in this translation unit. */
#include "town/map.h"

#endif
