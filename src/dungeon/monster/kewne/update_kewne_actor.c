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

static __inline__ void advance_kewne_bob(ActorRecord *actor, SpriteFrameState *sprite) {
    if (sprite->frame_index == 0 && sprite->frame_ticks == 1) {
        actor->action_count = 0;
        actor->action_work.height = 0;
    }
    if (sprite->frame_index >= 1 && sprite->frame_index <= 4) {
        s16 bob_tick = actor->action_count++;
        actor->action_work.height += rsin(bob_tick * 0xAA) << 5;
    } else {
        s16 bob_tick = actor->action_count++;
        actor->action_work.height += rsin(bob_tick * 0xAA) << 6;
    }
}

/* Update actor callbacks, movement, facing, animation, and ground height. */
void update_kewne_motion_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 direction_index;
    s16 previous_turn_updates;
    s16 height_offset;
    s16 ground_height;
    u16 anim_flags;
    u32 unground_mask;
    s32 actor_flags;
    s16 ground_offset;
    s32 bob_offset;
    s32 offscreen_or_hovering;
    FamiliarRecord *creature = &actor->creature;
    ActorActionHandler callback;
    u32 turn_flags = g_dungeon_status.flags;
    if (turn_flags & TURN_ACTORS_CHOOSE) {
        callback = actor->action_callback.handler;
        if (callback == update_kewne_turn) {
            callback(actor, position, sprite, actor);
        } else {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        }
        return;
    }
    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(actor, position, sprite, actor) != 0) {
        return;
    }
    if (actor->action_callback.handler != NULL) {
        actor->action_callback.handler(actor, position, sprite, actor);
    }
    kewne_callbacks[actor->action_id](actor, position, sprite, actor);
    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(actor, position, sprite, actor);
    }
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    if ((!(actor->creature.state_flags & ACTOR_HOVERING)) && (!(actor->action_state_flags & ACTION_NO_GRAVITY))) {
        position->velocity_z.v += actor->fall_ticks * FALL_SPEED_PER_TICK;
        actor->fall_ticks++;
    } else {
        actor->fall_ticks = 0;
    }
    actor->height_offset.value += position->velocity_z.v;
    direction_index = VIEW_DIRECTION(creature->facing);
    if (actor->sprite_direction != direction_index) {
        u8 *facing_frames = sprite->frameTable;
        set_sprite_group_frame(sprite, facing_frames[direction_index],
                               sprite->frame_index);
        actor->sprite_direction = direction_index;
    }
    if (dir_sprite_flag[direction_index] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
    anim_flags = sprite->flags;
    /* Select the animation path; afterwards offscreen_or_hovering carries the flight bit. */
    offscreen_or_hovering = anim_flags & SPRITE_OFFSCREEN;
    switch (offscreen_or_hovering) {
    case 0:
        apply_actor_status_tint(creature->state_flags, &sprite->color);
        if (!(creature->state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            creature->state_flags &= ~ACTOR_HOVERING;
        }
        creature->state_flags &= ~ACTOR_GROUNDED;
        offscreen_or_hovering = creature->state_flags & ACTOR_HOVERING;
        if (offscreen_or_hovering) {
            if ((!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) &&
                (sprite->frameTable == kewne_direction_frames)) {
                advance_kewne_bob(actor, sprite);
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_offset = actor->height_offset.parts.high;
                if (height_offset > HOVER_HEIGHT) {
                    actor->height_offset.parts.high = height_offset - HOVER_STEP;
                } else if (height_offset < HOVER_HEIGHT - HOVER_BAND) {
                    actor->height_offset.parts.high = height_offset + HOVER_STEP;
                }
            }
            break;
        }
        /* Fall through with zero flags to share the ground-physics path. */
    default:
        if (offscreen_or_hovering) {
            sprite->flags = (anim_flags & SPRITE_ANIM_PAUSED)
                                ? (anim_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED)))
                                : (anim_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
            unground_mask = ~ACTOR_GROUNDED;
            actor_flags = creature->state_flags;
            actor_flags &= unground_mask;
            creature->state_flags = actor_flags;
            actor_flags &= ACTOR_HOVERING;
            offscreen_or_hovering = actor_flags;
        }
        if (!offscreen_or_hovering) {
            bob_offset = actor->action_work.height;

            actor->action_count = 0;
            actor->action_work.height = 0;
            actor->height_offset.value -= bob_offset;
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                              creature->ground_height - HEIGHT_STEP);
                ground_offset = ground_height - creature->ground_height;
                if (ground_offset < actor->height_offset.parts.high) {
                    actor->height_offset.parts.high = ground_offset;
                    actor->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    creature->state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if ((!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) && (sprite->frameTable == kewne_direction_frames)) {
                advance_kewne_bob(actor, sprite);
            }
            if (!(actor->action_state_flags & ACTION_NO_GRAVITY)) {
                height_offset = actor->height_offset.parts.high;
                if (height_offset > HOVER_HEIGHT) {
                    actor->height_offset.parts.high = height_offset - HOVER_STEP;
                } else if (height_offset < HOVER_HEIGHT - HOVER_BAND) {
                    actor->height_offset.parts.high = height_offset + HOVER_STEP;
                }
            }
        }
    }
    actor_flags = creature->state_flags;

    if (actor_flags & ACTOR_REFRESH_GROUND) {
        creature->state_flags = actor_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                      creature->ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            actor->height_offset.parts.high += creature->ground_height - ground_height;
            creature->ground_height = ground_height;
        }
    }
    position->z.w.i = (creature->ground_height + actor->height_offset.parts.high) - actor->action_work.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
