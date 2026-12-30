#ifndef TOWN_PLAYER_POSITION_JUMP_CEILING_PROBES_AND_CLAMP_H
#define TOWN_PLAYER_POSITION_JUMP_CEILING_PROBES_AND_CLAMP_H
/* For a negative Z offset, use the greatest of four surface Z values minus one fixed-point step. If the player's Z
 * is at most that limit, set it to the limit and stop vertical motion. */

#include "common.h"
#include "shared/entity.h"
#include "town/scene/secondary_probe_samples_data.h"

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 unused[2];
} LocalVec;



s16 find_greatest_surface_z_over_probes(LocalVec *position, TownProbeSample *offsets, s32 count);
s16 query_offset_position_minus_z(LocalVec *position, TownProbeSample *offsets, s32 offset_index);
extern TownProbeSample *town_upper_bound_probe_samples_pointer;

extern s8 player_z_sync_flag;

extern s32 position_upper_bound_z_offset;

s32 query_position_upper_bound(ObjectPosition *position);
void set_player_z_and_sync_collision(ObjectPosition *motion, s32 z);
void update_position_upper_bound(ObjectPosition *position);

#endif
