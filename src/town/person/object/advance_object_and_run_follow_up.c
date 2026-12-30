#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/person/object.h"
#include "town/player.h"
#include "shared/direction.h"

/* Turn a quarter turn, advance Z and apply gravity. Call start_person_spinning_bounces if the updated Z velocity is nonnegative. */
void advance_object_and_run_follow_up(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->heading += ANGLE_QUARTER_TURN;
    position->z.v += position->velocity_z.v;
    add_vertical_gravity(position);
    if (position->velocity_z.v >= 0) {
        start_person_spinning_bounces(object, position, sprite);
    }
}
