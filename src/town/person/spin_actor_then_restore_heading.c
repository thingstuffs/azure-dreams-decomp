#include "common.h"
#include "town/person.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "shared/direction.h"

/* Turn the person back a quarter turn each tick; when the timer expires, apply the normal setup and restore the
 * original heading. */
void spin_actor_then_restore_heading(TownObjectRecord *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    obj->timer--;
    if (obj->timer <= 0) {
        reset_person_animation_and_script_handler(obj, position, sprite);
        obj->heading = obj->origin_heading;
        return;
    }
    obj->heading -= ANGLE_QUARTER_TURN;
}
