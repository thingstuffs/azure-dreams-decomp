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

#include "modules/dungeon_ovl_7f43f800_p01.h"

/* Update actor direction, copy linked output state, and propagate status flags. */
void update_boss_actor_direction_state(ActorRecord *actor_arg, ObjectPosition *position_arg, SpriteFrameState *sprite_arg)
{
    ActorRecord *actor;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *owner;
    ActorRecord *base;
    register ActorRecord *saved_base;
    SpriteFrameState *linked;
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

    actor = actor_arg;
    position = position_arg;
    sprite = sprite_arg;
    owner = actor->tail.scratch.ghosh_child.parent;
    linked = owner->sprite;
    source = owner->position;
    base = NODE_BODY(owner);
    saved_base = base;

    if (actor->action_id != 0) {
        return;
    }

    apply_monster_koyaw_data(base->flags1C, &sprite->color.c.r);
    if ((base->flags1C & 0x20) == 0) {
        advance_sprite_animation_and_textures(sprite);
    }

    if (linked->frameTable == ghosh_frame_set_2) {
        advance_sprite_animation_and_textures(sprite);
        advance_sprite_animation_and_textures(sprite);
    }

    old_angle = actor->facing;
    new_angle = base->facing;
    new_angle_bits = ((u16)base->facing);
    if (old_angle != new_angle) {
        u8 *facing_frames;

        actor->facing = new_angle_bits;
        facing_index = ((g_game_work.view.camera_rotation.parts.viewAngle + new_angle + 0x100) >> 9) & 7;
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[facing_index], 0);
    }

    direction_index = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7;
    direction_short = direction_index;
    if (actor->sprite_direction != direction_short) {
        u8 *facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[direction_short], 0);
        actor->sprite_direction = direction_index;
    }

    sprite->flags = linked->flags;
    position->x.w.i = source->x.w.i;
    position->y.w.i = source->y.w.i;
    position->z.w.i = source->z.w.i;

    effect_index = ((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7;
    effect = view_direction_depth_biases[effect_index];
    sprite->depth_bias = effect << 2;
    sprite->scale_x = linked->scale_x;
    sprite->scale_y = linked->scale_y;
    sprite->clut = linked->clut;

    if (owner->flags & 0x8000) {
        NODE_HEADER(actor)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }

    if (saved_base->action_id == 0x13) {
        actor->action_id++;
        NODE_HEADER(actor)->flags |= 0x8000;
        global_flags = object_flag_block.flags;
        actor->action_timer = 0;
        object_flag_block.flags = global_flags | 0x8000;
    }
}
