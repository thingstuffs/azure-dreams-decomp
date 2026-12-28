#include "common.h"
#include "shared/entity.h"
#include "town/person/state_updates.h"
#include "town/player.h"
#include "town/person/motion.h"

/* Moves the object by its vertical velocity and gravity; when it no longer rises, starts its next reaction. */
void advance_reaction_rise(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    add_vertical_gravity(position);
    if (position->velocity_z.v >= 0) {
        start_bounded_roaming(object, position, sprite);
    }
}
