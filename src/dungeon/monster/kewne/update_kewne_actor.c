#include "common.h"
#include "shared/entity.h"
#include "dungeon/monster/kewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "engine/texture.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "slus.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/monster/kewne_frames.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Update actor callbacks, movement, facing, animation, and ground height. */
void update_kewne_actor(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 direction_index;
    s32 view_direction;
    s16 old_state;
    s16 height_offset;
    s16 ground_height;
    u16 anim_flags;
    u32 clear_mask;
    s32 actor_flags;
    s32 bob_step;
    s16 ground_offset;
    s32 bob_offset;
    s32 physics_flags;
    ActorRecord *actor_base = actor;
    ActorActionHandler callback;
    u32 initial_flags = g_dungeon_status.flags;
    if (initial_flags & TURN_ACTORS_CHOOSE) {
        callback = actor->action_callback.handler;
        if (callback == dispatch_kewne_actions) {
            callback(actor, position, sprite, actor);
            return;
        }
        else {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    }
    old_state = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, position, sprite, actor) != 0) {
        return;
    }
    if (actor->action_callback.handler != 0) {
        actor->action_callback.handler(actor, position, sprite, actor);
    }
    kewne_callbacks[actor->action_id](actor, position, sprite, actor);
    if (old_state != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, position, sprite, actor);
    }
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    if ((!(actor->creature.state_flags & ACTOR_HOVERING)) && (!(actor->action_state_flags & ACTION_NO_GRAVITY))) {
        position->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    }
    else {
        actor->fall_ticks = 0;
    }
    actor->height_offset.value += position->velocity_z.v;
    view_direction = ((g_game_work.view.camera_rotation.parts.viewAngle + actor_base->creature.facing) + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
    bob_step = view_direction & DIRECTION_MASK;
    direction_index = bob_step;
    if (actor->sprite_direction != direction_index) {
        u8 *facing_frames = sprite->frameTable;
        set_sprite_group_frame(sprite, facing_frames[direction_index],
            sprite->frame_index);
        actor->sprite_direction = bob_step;
    }
    if (dir_sprite_flag[direction_index] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    }
    else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
    anim_flags = sprite->flags;
    /* Select the animation path; afterwards physics_flags carries the flight bit. */
    physics_flags = anim_flags & SPRITE_OFFSCREEN;
    switch (physics_flags) {
    case 0:
        apply_actor_status_tint(actor_base->creature.state_flags, &sprite->color);
        if (!(actor_base->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        }
        else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            actor_base->creature.state_flags &= ~ACTOR_HOVERING;
        }
        actor_base->creature.state_flags &= ~ACTOR_GROUNDED;
        physics_flags = actor_base->creature.state_flags & ACTOR_HOVERING;
        if (physics_flags) {
            if ((!(sprite->flags & SPRITE_UPDATED_THIS_FRAME))
                && (sprite->frameTable == kewne_direction_frames)) {
                if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
                    actor->action_count = 0;
                    actor->action_work.height = 0;
                }
                if (sprite->frame_index >= 1 && sprite->frame_index <= 4) {
                    s16 bob_tick = actor->action_count;
                    actor->action_count++;
                    actor->action_work.height += rsin(bob_tick * 0xAA) << 5;
                }
                else {
                    s16 bob_tick = actor->action_count;
                    actor->action_count++;
                    actor->action_work.height += rsin(bob_tick * 0xAA) << 6;
                }
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_offset = actor->height_offset.parts.high;
                if (height_offset > HOVER_HEIGHT) {
                    actor->height_offset.parts.high = height_offset - HOVER_STEP;
                }
                else if (height_offset < HOVER_HEIGHT - HOVER_BAND) {
                    actor->height_offset.parts.high = height_offset + HOVER_STEP;
                }
            }
            break;
        }
        /* Fall through with zero flags to share the ground-physics path. */
    default:
        if (physics_flags) {
            sprite->flags = (anim_flags & SPRITE_ANIM_PAUSED) ? (anim_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED))) : (anim_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            clear_mask = ~ACTOR_GROUNDED;
            actor_flags = actor_base->creature.state_flags;
            actor_flags &= clear_mask;
            actor_base->creature.state_flags = actor_flags;
            actor_flags &= ACTOR_HOVERING;
            physics_flags = actor_flags;
        }
        if (!physics_flags) {
            bob_offset = actor->action_work.height;

            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->height_offset.value -= bob_offset;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                    actor_base->creature.ground_height - HEIGHT_STEP);
                ground_offset = ground_height - actor_base->creature.ground_height;
                if (ground_offset < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_offset;
                    actor->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    actor_base->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
        else {
            if ((!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) && (sprite->frameTable == kewne_direction_frames)) {
                if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
                    actor->action_count = 0;
                    actor->action_work.height = 0;
                }
                if (sprite->frame_index >= 1 && sprite->frame_index <= 4) {
                    s16 bob_tick = actor->action_count;
                    actor->action_count++;
                    actor->action_work.height += rsin(bob_tick * 0xAA) << 5;
                }
                else {
                    s16 bob_tick = actor->action_count;
                    actor->action_count++;
                    actor->action_work.height += rsin(bob_tick * 0xAA) << 6;
                }
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_offset = actor->height_offset.parts.high;
                if (height_offset > HOVER_HEIGHT) {
                    actor->height_offset.parts.high = height_offset - HOVER_STEP;
                }
                else if (height_offset < HOVER_HEIGHT - HOVER_BAND) {
                    actor->height_offset.parts.high = height_offset + HOVER_STEP;
                }
            }
        }
    }
    actor_flags = actor_base->creature.state_flags;

    if (actor_flags & ACTOR_REFRESH_GROUND) {
        actor_base->creature.state_flags = actor_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            actor_base->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            actor->height_offset.parts.high += actor_base->creature.ground_height - ground_height;
            actor_base->creature.ground_height = ground_height;
        }
    }
    position->z.w.i = (actor_base->creature.ground_height + actor->height_offset.parts.high) - actor->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
