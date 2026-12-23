#include "common.h"
#include "shared/town_object.h"
#include "shared/position_views.h"





#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
/* Decrement the countdown and ease the current values toward their targets. */
void tick_countdown_toward_target(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u32 target_delta;

    object->timer--;
    if (object->timer <= 0) {
        apply_object_setup_and_update(object, position, sprite);
    }
    position->x.w.i += (object->origin_x - position->x.w.i) / 2;
    target_delta = object->origin_y - position->y.w.i;
    position->z.w.i += (0 - position->z.w.i) / 2;
    position->y.w.i += (s32) (target_delta + (target_delta >> 0x1F)) >> 1;
}
