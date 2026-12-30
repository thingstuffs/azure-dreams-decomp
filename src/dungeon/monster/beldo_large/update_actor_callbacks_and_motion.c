#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"

#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/object_links.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "dungeon/actor/position.h"
#include "dungeon/item.h"
#include "engine/entity.h"
#include "engine/object.h"

#include "engine/sprite/set_sprite_group_frame.h"
#include "slus.h"
#include "engine/texture.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"

/* Updates actor callbacks, facing, movement, and terrain height. */
void update_beldo_large_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    void *call_owner;
    ObjectPosition *call_motion;
    SpriteFrameState *call_sprite;
    ActorRecord *actor = body;
    s16 previous_turn_updates;
    s16 direction;
    u32 view_facing;
    ActorActionHandler special_callback;
    ActorActionHandler update_callback;
    s16 terrain_height;
    s32 actor_flags;
    s32 slot_index;
    ActorRecord *familiar;
    SpriteFrameState *familiar_sprite;
    u16 sprite_flags;
    u16 height;
    s32 signed_height;
    s32 height_offset;

    if (body->tail.scratch.beldo_large.step == 0 && !(GAME_STATE->log.head.flags & LOG_PLAYBACK) &&
        (s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) {
        body->tail.scratch.beldo_large.step = 1;
        queue_pool_service_script(beldo_first_update_pool_script);
        body->creature.pending_turn_updates = 0;
        body->action_phase = 0;
    }

    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        for (slot_index = 1; slot_index >= 0; slot_index--) {
            familiar = dungeon_player_actor->actor.tail.player.familiars[slot_index];
            if (familiar != NULL) {
                familiar_sprite = NODE_HEADER(familiar)->sprite;
                familiar_sprite->flags &= ~SPRITE_UPDATED_THIS_FRAME;
            }
        }
    }

    if (body->tail.scratch.beldo_large.state == BELDO_SPEED_UP) {
        set_or_clear_actor_status_slot(actor, STATUS_SPEED, 1);
    } else {
        end_actor_status_effects(actor, STATUS_SPEED);
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        special_callback = body->action_callback.handler;
        if (special_callback == update_beldo_large_turn) {
            special_callback(body, position, sprite, actor);
            return;
        } else {
            actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
            return;
        }
    }

    call_owner = body;
    call_motion = position;
    call_sprite = sprite;

    previous_turn_updates = actor->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(call_owner, call_motion, call_sprite, actor) != 0) {
        return;
    }

    update_callback = body->action_callback.handler;
    if (update_callback != NULL) {
        update_callback(body, position, sprite, actor);
    }
    beldo_large_callbacks[body->action_id](body, position, sprite, actor);
    if (previous_turn_updates != actor->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, actor);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        u16 frame_status;
        u16 cleared_status;
        view_facing = g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2;
        view_facing = (s32)view_facing >> DIRECTION_SHIFT;
        direction = view_facing & DIRECTION_MASK;
        if (body->sprite_direction != direction) {
            u8 *direction_groups = sprite->frameTable;
            if (direction_groups != NULL) {
                set_sprite_group_frame(sprite, direction_groups[direction], sprite->frame_index);
            }
            body->sprite_direction = direction;
        }

        frame_status = sprite->flags;
        cleared_status = frame_status & ~SPRITE_FLIP_X;
        sprite->flags = cleared_status;
        if (!(actor->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(frame_status & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags = cleared_status | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        apply_actor_status_tint(actor->creature.state_flags, &sprite->color);
    } else {
        sprite->flags = (sprite_flags & SPRITE_ANIM_PAUSED)
                            ? (sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED)))
                            : (sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }
    body->height_offset.value += position->velocity_z.v;

    if (!(body->action_state_flags & ACTION_NO_LANDING) &&
        ((terrain_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                         actor->creature.ground_height - HEIGHT_STEP)),
         terrain_height < TERRAIN_NO_FLOOR)) {
        height_offset = body->height_offset.parts.high;
        signed_height = actor->creature.ground_height;
        height = actor->creature.ground_height;
        if (height_offset + signed_height < terrain_height) {
            actor->creature.state_flags &= ~ACTOR_GROUNDED;
        } else {
            if (terrain_height >= signed_height) {
                body->height_offset.value = 0;
            } else {
                body->height_offset.parts.high = terrain_height - height;
            }
            position->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->fall_ticks = 0;
        }
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_REFRESH_GROUND) {
            actor->creature.state_flags = actor_flags & ~ACTOR_REFRESH_GROUND;
            terrain_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                           actor->creature.ground_height - HEIGHT_STEP);
            body->height_offset.parts.high += actor->creature.ground_height - terrain_height;
            actor->creature.ground_height = terrain_height;
        }
    } else {
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i = body->tail.scratch.beldo_large.shake_step +
                      (actor->creature.ground_height +
                       body->height_offset.parts.high);
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
