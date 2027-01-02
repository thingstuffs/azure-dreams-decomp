#include "common.h"
#include "town/scene/collision.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "town/event/motion.h"
#include "town/scene/motion.h"
#include "town/menu/indexed_effect_vectors_g00583.h"

/* Starts moving an object to the player: turns its collision off, stops it, sets the target height and hands over to
 * update_motion_toward_town_target. */
void init_target_motion(TownObjectRecord *owner, struct MovingCollider *collider, ObjectPosition *motion,
                        SpriteFrameState *sprite) {
    s32 target_z;

    collider->head.active = 0;
    target_z = view_reference_entity.z.v + town_target_height_offset;
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
    motion->z.v = target_z;
    resolve_collider_overlaps(collider, motion);
    owner->state_callback = update_motion_toward_town_target;
    owner->timer = 4;
}
