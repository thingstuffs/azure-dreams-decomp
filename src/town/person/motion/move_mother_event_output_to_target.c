#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"


/* The +8 position link of the scene-list anchor. */
#include "town/person/motion.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"



/* Move the output toward the target position until the object countdown expires. */
void move_mother_event_output_to_target(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite) {
    s16 signed_frames;
    u16 target_x;
    u16 target_y;
    u16 frames;

    target_x = D_800834A0->x.w.i;
    target_y = D_800834A0->y.w.i - 0x42;
    frames = --object->timer;
    signed_frames = (s16)frames;

    if (signed_frames <= 0) {
        apply_object_setup_and_update(object, position, sprite);
        position->x.w.i = target_x;
        position->y.w.i = target_y;
        return;
    }

    position->x.w.i =
        (position->x.w.i +
              ((s16)target_x - position->x.w.i) /
              signed_frames);
    position->y.w.i =
        ((u16)position->y.w.i +
              ((s16)target_y - position->y.w.i) /
              object->timer);
}
