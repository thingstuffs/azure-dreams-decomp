#ifndef TOWN_PLAYER_POSITION_UPPER_BOUND_G00540_H
#define TOWN_PLAYER_POSITION_UPPER_BOUND_G00540_H
/* shared declarations for position upper bound. */

#include "common.h"
#include "shared/entity.h"
#include "town/scene/secondary_probe_samples_data.h"

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 unused[2];
} LocalVec;


struct EntityRec;

s16 max_position_minus_z(LocalVec *position, TownProbeSample *offsets, s32 count);
s16 query_offset_position_minus_z(LocalVec *position, TownProbeSample *offsets, s32 offset_index);
extern TownProbeSample *town_upper_bound_probe_samples_pointer;

extern s8 player_z_sync_flag;

extern s32 position_upper_bound_z_offset;

/* Functions defined in this file. */
s32 query_position_upper_bound(ObjectPosition *position);
void set_player_z_and_sync_collision(ObjectPosition *motion, s32 value);
void update_position_upper_bound(ObjectPosition *position);

#endif
