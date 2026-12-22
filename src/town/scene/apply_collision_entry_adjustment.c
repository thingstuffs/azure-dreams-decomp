#include "shared/game_work.h"
#include "town/scene/collision.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
/*
 * For an unflagged entry, subtracts its adjustment from the current value and clears the pending
 * delta. Increments the selected slot byte and stores the entry value in the indexed word table.
 */
void apply_collision_entry_adjustment(MovingCollider *state_base, ObjectPosition *motion, CollisionScratch *scratch)
{
    int adjusted_value;
    if (scratch->face_x == 0) {
        adjusted_value = motion->x.v - scratch->x_near;
        motion->velocity_x.v = 0;
        motion->x.v = adjusted_value;
    }
    state_base->pending_flags[scratch->axis_x]++;
    state_base->slots[scratch->axis_x] = scratch->other;
}
