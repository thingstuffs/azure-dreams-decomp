#include "common.h"
#include "town/scene/collision.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "town/player/position.h"
#include "town/scene/motion.h"
#include "town.h"
#include "town/event/motion.h"
#include "town/menu/indexed_effect_vectors_g00583.h"

/* Update motion toward the shared target and advance state when the countdown expires. */
void update_motion_toward_shared_target(TownObjectRecord *object, struct MovingCollider *collider,
                                        ObjectPosition *motion, struct SpriteFrameState *sprite) {
    s32 position;

    position = motion->z.v;
    motion->velocity_z.v = ((view_reference_entity.z.v + town_target_height_offset) - position) / 2;
    add_motion_deltas_to_position(motion);
    apply_bound_adjustments(collider, motion);
    resolve_collider_overlaps(collider, motion);
    object->timer--;
    if (object->timer <= 0) {
        init_target_motion(object, collider, motion, sprite);
    }
}
