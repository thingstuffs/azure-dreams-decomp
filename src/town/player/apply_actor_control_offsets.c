#include "common.h"
#include "shared/vector.h"
#include "town/player.h"
#include "town/scene/collision.h"


/* Applies the enabled movement offsets, adding the z offset only when positive. */
void apply_actor_control_offsets(ObjectPosition *out) {
    s32 z_offset;

    if (town_actor_control.collider.pending_flags[1] != 0) {
        out->x.v += town_actor_control.collider.slots[1]->position->velocity_x.v;
        out->y.v += town_actor_control.collider.slots[1]->position->velocity_y.v;
        z_offset = town_actor_control.collider.slots[1]->position->velocity_z.v;
        if (z_offset > 0) {
            out->z.v += z_offset;
        }
    }
}
