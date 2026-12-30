#include "common.h"
#include "town/scene/collision.h"
#include "shared/entity_objects.h"
#include "town/player/position.h"
#include "town/scene/motion.h"
#include "town.h"
#include "town/event/motion.h"
#include "town/event/object.h"

/* Update target-relative motion and advance when the countdown expires. */
void update_motion_toward_town_target(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion,
                                      struct SpriteFrameState *sprite) {
    motion->velocity_x.v = (view_reference_entity.x.v - motion->x.v) / 2;
    motion->velocity_y.v = (view_reference_entity.y.v - motion->y.v) / 2;
    add_motion_deltas_to_position(motion);
    apply_bound_adjustments(collider, motion);
    resolve_collider_overlaps(collider, motion);
    object->timer--;
    if (object->timer <= 0) {
        init_carried_object_and_play_music_box(object, collider, motion, sprite);
    }
}
