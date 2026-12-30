#include "town/person/object.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/town_object.h"

struct SpriteFrameState;

/* Counts down to a transition and moves halfway toward the target with a Y offset. */
void move_halfway_toward_transition_target(TownObjectRecord *object, ObjectPosition *position,
                                           struct SpriteFrameState *sprite) {
    object->timer--;
    if (object->timer <= 0) {
        object->work_90 = 1;
        start_person_counted_jump(object, position, sprite);
    }

    position->x.w.i += (-position->x.w.i + scene_object_list_anchor.position->x.w.i) / 2;
    position->y.w.i += (scene_object_list_anchor.position->y.w.i + 0x10 - position->y.w.i) / 2;
    position->z.w.i += (-position->z.w.i + scene_object_list_anchor.position->z.w.i) / 2;
}
