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


/* Creates an effect relative to the origin and initializes its motion and appearance. */
void create_timed_collision_effect(ActorRecord *unused_0, ObjectPosition *origin_ptr_in, SpriteFrameState *unused_2, s16 offset_x, s16 offset_y, s16 offset_z) {
    void *origin_ptr;
    u16 render_flags;
    ObjectPosition *origin;
    u16 x;
    s16 y;
    s16 z;
    s32 size;
    SpriteFrameState *render;
    SpriteFrameState *sprite;
    OriginMotionEffectBody *motion;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    origin_ptr = origin_ptr_in;

    origin = origin_ptr;
    x = offset_x;
    y = offset_y;
    z = offset_z;
    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        motion = NODE_BODY(effect);
        motion->lifetime = 0x1E;
        motion->lifetime_divisor = 0x1E;
        effect->update_callback = update_effect_collision_and_lifetime;
        register_node(effect, project_sprite_chain);
        render = effect->sprite;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        size = 0x60;
        render->tpage_abr = size;
        render->depth_bias = 0;
        render_flags = render->flags;
        render->flags = (u16)(render_flags | SPRITE_FLIP_Y);
        position = effect->position;
        position->x.w.i = x;
        position->y.w.i = (u16)y;
        position->z.w.i = (u16)z;
        motion->velocity_z = 0x40000;
        motion->acceleration_z = 0x8000;
        motion->velocity_x = (s32)((s32)position->x.v >> 1);
        motion->velocity_y = (s32)((s32)position->y.v >> 1);
        if (motion->velocity_x == 0) {
            motion->velocity_x = (s32)(((rand() & 0x1F) - 0x10) << 0xF);
            motion->velocity_y = (s32)(((rand() & 0x1F) - 0x10) << 0xF);
        }
        motion->acceleration_x = (s32)(0 - ((s32)motion->velocity_x >> 4));
        motion->acceleration_y = (s32)(0 - ((s32)motion->velocity_y >> 4));
        position->x.w.i = (u16)(((u16)(position->x.w.i)) + origin->x.w.i);
        position->y.w.i = (u16)(((u16)(position->y.w.i)) + origin->y.w.i);
        position->z.w.i = (u16)(((u16)(position->z.w.i)) + origin->z.w.i);
        sprite = effect->sprite;
        sprite->scale_x = 0xC00;
        sprite->scale_y = 0xC00;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        sprite->clut = 0x7DCF;
        sprite->flags = (u16)(sprite->flags | SPRITE_OWN_CLUT);
        select_record_entry_and_value(sprite, effect_sprite_sources, 0);
    }
}

