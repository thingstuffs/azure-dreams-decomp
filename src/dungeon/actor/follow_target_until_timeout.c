#include "town.h"
#include "town/event/object.h"
#include "town/scene/motion.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "town/player/position.h"
#include "dungeon/actor.h"





/* Updates motion toward the target and handles countdown expiration. */
void follow_target_until_timeout(TownObjectRecord *entity, struct MovingCollider *collider, ObjectPosition *motion, struct SpriteFrameState *sprite) {
    ObjectPosition *target_pos;

    target_pos = &view_reference_entity;
    motion->velocity_x.v = ((s32) (target_pos->x.v - motion->x.v) / 2);
    motion->velocity_y.v = ((s32) (target_pos->y.v - motion->y.v) / 2);
    add_motion_deltas_to_position(motion);
    apply_bound_adjustments(collider, motion);
    resolve_collider_overlaps(collider, motion);
    entity->timer--;
    if ((s16)entity->timer <= 0) {
        initialize_object_and_maybe_play_sound(entity, collider, motion, sprite);
    }
}
