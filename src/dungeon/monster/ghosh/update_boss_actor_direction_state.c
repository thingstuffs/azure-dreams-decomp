#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/item.h"
#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"
#include "slus.h"
#include "dungeon/monster/ghosh_frames.h"

typedef struct S_80172610_2 {
    u8 pad_00[0x1C];
    union { void * p; u32 i; } unk_1C;   /* accessed as both */
    u8 pad_20[0xA];
    s16 unk_2A;
} S_80172610_2;   /* base in update_boss_actor_direction_state */

typedef struct S_80172610_3 {
    u8 pad_00[0x12];
    u16 unk_12;
    u16 unk_14;
    u8 pad_16[0x6];
    u16 unk_1C;
    u16 unk_1E;
    u8 pad_20[0xC];
    u8 * unk_2C;
} S_80172610_3;   /* linked in update_boss_actor_direction_state */

typedef struct S_80172610_4 {
    u8 pad_00[0x6];
    s16 unk_06;
    u8 pad_08[0xA];
    u16 unk_12;
    u16 unk_14;
    u8 pad_16[0x6];
    u16 unk_1C;
    u16 unk_1E;
    u8 pad_20[0xC];
    u8 * unk_2C;
} S_80172610_4;   /* context in update_boss_actor_direction_state */


   /* output in update_boss_actor_direction_state */

   /* source in update_boss_actor_direction_state */

typedef struct S_80172610_8 {
    u8 pad_00[0x9A];
    u8 unk_9A;
} S_80172610_8;   /* saved_base in update_boss_actor_direction_state */

#include "modules/dungeon_ovl_7f43f800_p01.h"

/* Update actor direction, copy linked output state, and propagate status flags. */
void update_boss_actor_direction_state(ActorRecord *actor_data, void *output_data, SpriteFrameState *context_data)
{
    ActorRecord *actor;
    ObjectPosition *output;
    SpriteFrameState *context;
    ObjectNodeHeader *owner;
    S_80172610_2 *base;
    register u8 *saved_base;
    S_80172610_3 *linked;
    ObjectPosition *source;
    s32 facing_index;
    s32 direction_index;
    s32 effect_index;
    s32 global_flags;
    s16 direction_short;
    s32 effect;
    s16 old_angle;
    s16 new_angle;
    u16 new_angle_bits;

    actor = actor_data;
    output = output_data;
    context = context_data;
    owner = actor->unk_AC.address;
    linked = (S_80172610_3 *)owner->sprite;
    source = owner->position;
    base = (S_80172610_2 *)NODE_BODY(owner);
    saved_base = (u8 *)base;

    if (actor->action_id != 0) {
        return;
    }

    apply_monster_koyaw_data(base->unk_1C.p, &context->color.c.r);
    if ((base->unk_1C.i & 0x20) == 0) {
        advance_sprite_animation_and_textures(context);
    }

    if (linked->unk_2C == ghosh_frame_set_2) {
        advance_sprite_animation_and_textures(context);
        advance_sprite_animation_and_textures(context);
    }

    old_angle = actor->facing;
    new_angle = base->unk_2A;
    new_angle_bits = ((u16)base->unk_2A);
    if (old_angle != new_angle) {
        actor->facing = new_angle_bits;
        facing_index = ((g_game_work.view.camera_rotation.parts.viewAngle + new_angle + 0x100) >> 9) & 7;
        select_sprite_entry(context, (*((((S_80172610_4 *)context)->unk_2C) + facing_index)), 0);
    }

    direction_index = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7;
    direction_short = direction_index;
    if (actor->sprite_direction != direction_short) {
        select_sprite_entry(context, (*((((S_80172610_4 *)context)->unk_2C) + direction_short)), 0);
        actor->sprite_direction = direction_index;
    }

    context->flags = linked->unk_14;
    output->x.w.i = source->x.w.i;
    output->y.w.i = source->y.w.i;
    output->z.w.i = source->z.w.i;

    effect_index = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7;
    effect = view_direction_depth_biases[effect_index];
    context->depth_bias = effect << 2;
    context->scale_x = linked->unk_1C;
    context->scale_y = linked->unk_1E;
    context->clut = linked->unk_12;

    if (owner->flags & 0x8000) {
        NODE_HEADER(actor)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    if (((S_80172610_8 *)saved_base)->unk_9A == 0x13) {
        actor->action_id++;
        NODE_HEADER(actor)->flags |= 0x8000;
        global_flags = object_flag_block.flags;
        actor->action_timer = 0;
        object_flag_block.flags = global_flags | 0x8000;
    }
}
