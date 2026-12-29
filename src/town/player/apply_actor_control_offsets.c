#include "common.h"
#include "shared/vector.h"
#include "town/player.h"
#include "town/scene/collision.h"


/* Applies the enabled movement offsets, adding the z offset only when positive. */
void apply_actor_control_offsets(ObjectPosition *position) {
    s32 z_offset;

    if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        position->x.v += town_actor_control.collider.slots[CONTACT_MAX_Z]->position->velocity_x.v;
        position->y.v += town_actor_control.collider.slots[CONTACT_MAX_Z]->position->velocity_y.v;
        z_offset = town_actor_control.collider.slots[CONTACT_MAX_Z]->position->velocity_z.v;
        if (z_offset > 0) {
            position->z.v += z_offset;
        }
    }
}
