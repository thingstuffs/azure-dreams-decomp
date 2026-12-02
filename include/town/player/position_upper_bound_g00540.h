#ifndef TOWN_PLAYER_POSITION_UPPER_BOUND_G00540_H
#define TOWN_PLAYER_POSITION_UPPER_BOUND_G00540_H
/* shared declarations for position upper bound. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80099028, CL:town/func_80099080, PD:town/engine:800FE5D4. */

#include "common.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "town/scene/secondary_probe_samples_data.h"

typedef struct {
    u32 x;
    s32 y;
    s32 z;
} Vec3i;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 unused[2];
} LocalVec;

/* extern */
struct EntityRec;

s16 max_position_minus_z(LocalVec *context, TownProbeSample *offsets, s32 count);
s16 query_offset_position_minus_z(LocalVec *position, TownProbeSample *offsets, s32 offset_index);
extern TownProbeSample *town_upper_bound_probe_samples_pointer;
/* extern */
extern s8 D_800CFCE8;

extern s32 D_800FE5D4;

/* Functions defined in this translation unit. */
s32 query_position_upper_bound(ObjectPosition *position);
void set_player_z_and_sync_collision(ObjectPosition *record, s32 value);
void update_position_upper_bound(ObjectPosition *record);

#endif
