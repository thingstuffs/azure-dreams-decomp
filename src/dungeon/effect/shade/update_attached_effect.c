#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/shade.h"
#include "engine/entity.h"
#include "dungeon/effect/shade_callbacks_api.h"


/* Updates an attached effect's position, color, growth, and removal flags. */
void update_attached_effect(AttachedEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *target;
    ObjectNodeHeader *target_header;
    ObjectPosition *target_position;

    target = effect->target;
    target_position = NODE_HEADER(target)->position;
    target_header = NODE_HEADER(target);
    position->x.w.i = target_position->x.w.i;
    position->y.w.i = target_position->y.w.i;
    position->z.w.i = target_position->z.w.i - 0x32;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x28;
    sprite->angle_z += 0x190;
    if (effect->color_mask & 1) {
        sprite->color.c.r = 0x64;
    }
    if (effect->color_mask & 2) {
        sprite->color.c.g = 0x64;
    }
    if (effect->color_mask & 4) {
        sprite->color.c.b = 0x64;
    }
    if (sprite->scale_x < 0x1800U) {
        sprite->scale_x = sprite->scale_y = (sprite->scale_y + 0x190);
    }
    if (get_entity_effect_value(&target->creature, STATUS_DAMAGE_GUARD) == 0) {
        NODE_MARK_REMOVE(effect);
    }
    if (target_header->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(effect);
    }
}
