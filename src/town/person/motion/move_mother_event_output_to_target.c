#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"

#include "shared/object_node.h"
#include "town/person/motion.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Move the output toward the target position until the object countdown expires. */
void move_mother_event_output_to_target(TownObjectRecord *object, ObjectPosition *position,
                                        struct SpriteFrameState *sprite) {
    s16 signed_frames;
    s16 target_x;
    s16 target_y;
    u16 frames;

    target_x = scene_object_list_anchor.position->x.w.i;
    target_y = scene_object_list_anchor.position->y.w.i - 66;
    frames = --object->timer;
    signed_frames = frames;

    if (signed_frames <= 0) {
        reset_person_animation_and_script_handler(object, position, sprite);
        position->x.w.i = target_x;
        position->y.w.i = target_y;
        return;
    }

    position->x.w.i += (target_x - position->x.w.i) / signed_frames;
    position->y.w.i += (target_y - position->y.w.i) / object->timer;
}
