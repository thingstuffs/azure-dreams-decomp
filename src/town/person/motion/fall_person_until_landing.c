#include "common.h"
#include "shared/entity.h"

#include "town/person/object_setup.h"
#include "town/player.h"
#include "town/person/object.h"
#include "town/person.h"

/* Apply gravity until the person's whole Z passes the landing limit. Clamp it there and restore the normal animation
 * and script handler. */
void fall_person_until_landing(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 limit;

    position->z.v += position->velocity_z.v;
    limit = get_clamped_transform_coordinate(position);
    if (limit < position->z.w.i) {
        limit = get_clamped_transform_coordinate(position);
        position->z.w.i = limit;
        reset_person_animation_and_script_handler(object, position, sprite);
        return;
    }
    add_vertical_gravity(position);
}
