#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"

#include "town/person/object_setup.h"
#include "town/player.h"
#include "town/person/object.h"

/* Lets the person fall; at the ground snaps it there, stops the fall and restores the regular pose and handler. */
void fall_person_after_apex(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    if (query_ground_height(position) < position->z.w.i) {
        position->z.w.i = query_ground_height(position);
        position->velocity_z.v = 0;
        reset_person_animation_and_script_handler(object, position, sprite);
        return;
    }
    add_vertical_gravity(position);
}
