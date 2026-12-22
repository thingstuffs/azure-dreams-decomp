#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"


#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/position.h"

/* Ease the position toward its target, snapping to it when the timer expires. */
void ease_reaction_position_to_target(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    s32 x_delta;
    s32 y_delta;
    s32 z_delta;
    u16 timer;

    object->timer--;
    if ((s16)object->timer <= 0) {
        apply_object_setup_and_update(object, position, sprite);
        position->x.w.i = ((u16)object->origin_x);
        position->y.w.i = object->origin_y;
        position->z.w.i = 0;
        return;
    }

    x_delta = (s16)((u16)object->origin_x) -
            (s16)((u16)position->x.w.i);
    position->x.w.i =
        (((u16)position->x.w.i) + (x_delta / 8));

    y_delta = object->origin_y - position->y.w.i;
    position->y.w.i += y_delta / 8;

    z_delta = -position->z.w.i;
    position->z.w.i += z_delta / 8;
}
