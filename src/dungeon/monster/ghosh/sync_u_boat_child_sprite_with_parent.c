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

#include "dungeon/effect/sprite/directional_depth_bias.h"
#include "shared/actor_status_flags.h"

/* Follow the U-Boat's position, facing, size and palette. Tint the child from the parent's status and remove it on
 * dive or parent removal. */
void sync_u_boat_child_sprite_with_parent(ActorRecord *actor_arg, ObjectPosition *position_arg,
                                          SpriteFrameState *sprite_arg) {
    ActorRecord *actor;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *owner;
    ActorRecord *parent_actor;
    ActorRecord *saved_parent;
    SpriteFrameState *parent_sprite;
    ObjectPosition *source;
    s32 facing_index;
    s32 direction_index;
    s32 view_direction;
    s32 global_flags;
    s16 direction_short;
    s32 depth_bias;
    s16 old_angle;
    s16 new_angle;
    u16 new_angle_bits;

    actor = actor_arg;
    position = position_arg;
    sprite = sprite_arg;
    owner = actor->tail.scratch.ghosh_child.parent;
    parent_sprite = owner->sprite;
    source = owner->position;
    parent_actor = NODE_BODY(owner);
    saved_parent = parent_actor;

    if (actor->action_id != 0) {
        return;
    }

    apply_actor_status_tint(parent_actor->creature.state_flags, &sprite->color);
    if ((parent_actor->creature.state_flags & ACTOR_PARALYZED) == 0) {
        advance_sprite_animation_and_textures(sprite);
    }

    if (parent_sprite->frameTable == ghosh_uboat_move_direction_frames) {
        advance_sprite_animation_and_textures(sprite);
        advance_sprite_animation_and_textures(sprite);
    }

    old_angle = actor->creature.facing;
    new_angle = parent_actor->creature.facing;
    new_angle_bits = parent_actor->creature.facing;
    if (old_angle != new_angle) {
        u8 *facing_frames;

        actor->creature.facing = new_angle_bits;
        facing_index = VIEW_DIRECTION(new_angle);
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[facing_index], 0);
    }

    direction_index = VIEW_DIRECTION(actor->creature.facing);
    direction_short = direction_index;
    if (actor->sprite_direction != direction_short) {
        u8 *facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[direction_short], 0);
        actor->sprite_direction = direction_index;
    }

    sprite->flags = parent_sprite->flags;
    position->x.w.i = source->x.w.i;
    position->y.w.i = source->y.w.i;
    position->z.w.i = source->z.w.i;

    view_direction = VIEW_DIRECTION(actor->creature.facing);
    depth_bias = view_direction_depth_biases[view_direction];
    sprite->depth_bias = depth_bias << 2;
    sprite->scale_x = parent_sprite->scale_x;
    sprite->scale_y = parent_sprite->scale_y;
    sprite->clut = parent_sprite->clut;

    if (owner->flags & NODE_REMOVE) {
        NODE_MARK_REMOVE(actor);
    }

    if (saved_parent->action_id == 0x13) {
        actor->action_id++;
        NODE_HEADER(actor)->flags |= NODE_REMOVE;
        global_flags = object_flag_block.flags;
        actor->action_timer = 0;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
    }
}
