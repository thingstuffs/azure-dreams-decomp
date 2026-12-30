#include "shared/object_node.h"
#include "slus.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/effect.h"

/* Creates an effect relative to the origin and initializes its motion and appearance. */
void create_timed_collision_effect(ActorRecord *unused_actor, ObjectPosition *origin_ptr_in,
                                   SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z) {
    void *origin_ptr;
    ObjectPosition *origin;
    u16 x;
    SpriteFrameState *render;
    SpriteFrameState *sprite;
    OriginMotionEffectBody *motion;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    origin_ptr = origin_ptr_in;

    origin = origin_ptr;
    x = offset_x;
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        motion = NODE_BODY(effect);
        motion->lifetime = 30;
        motion->lifetime_divisor = 30;
        effect->update_callback = update_effect_collision_and_lifetime;
        register_node(effect, project_sprite_chain);
        render = effect->sprite;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr = BLEND_ADD_QUARTER;
        render->depth_bias = 0;
        render->flags |= SPRITE_FLIP_Y;
        position = effect->position;
        position->x.w.i = x;
        position->y.w.i = offset_y;
        position->z.w.i = offset_z;
        motion->velocity_z = 0x40000;
        motion->acceleration_z = 0x8000;
        motion->velocity_x = position->x.v >> 1;
        motion->velocity_y = position->y.v >> 1;
        if (motion->velocity_x == 0) {
            motion->velocity_x = ((rand() & 0x1F) - 0x10) << 15;
            motion->velocity_y = ((rand() & 0x1F) - 0x10) << 15;
        }
        motion->acceleration_x = 0 - (motion->velocity_x >> 4);
        motion->acceleration_y = 0 - (motion->velocity_y >> 4);
        position->x.w.i += origin->x.w.i;
        position->y.w.i += origin->y.w.i;
        position->z.w.i += origin->z.w.i;
        sprite = effect->sprite;
        sprite->scale_x = ONE * 3 / 4;
        sprite->scale_y = ONE * 3 / 4;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
    }
}
