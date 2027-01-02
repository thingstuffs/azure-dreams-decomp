#include "common.h"
#include "shared/action_log_codes.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "slus.h"

/* The player as a frog: the hop to the next tile, and the attack.
 *
 * Inferred to be one original file from its switch tables: they lie on the disc in the order of their routines,
 * and between two of them stands the filling word that the compiler writes only inside a file. */

/* Carries out the player's hop to the next tile, then springs a trap there or gives back control. */
void update_player_hop_to_tile(PlayerRecord *action, ObjectPosition *motion, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 state;
    state = action->actor.action_phase;
    switch (state) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        action->actor.action_timer--;
        if (action->actor.action_timer > 0)
            return;
        state = action->actor.action_phase;
        if (state == PLAYER_HOP_BEGIN) {
            motion->velocity_z.v = WORLD_UNITS(-16);
        } else if (state == PLAYER_HOP_LOW_BEGIN) {
            motion->velocity_z.v = WORLD_UNITS(-8);
        } else {
            motion->velocity_z.v = WORLD_UNITS(-20);
        }
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        action->actor.action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        action->actor.action_phase++;
        play_sound_if_enabled(AUDIO_JUMP);
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            motion->velocity_x.v =
                (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) / g_dungeon_status.movement_frames_left;
            motion->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 16) / g_dungeon_status.movement_frames_left;
        }
        g_dungeon_status.movement_frames_left--;
        if (g_dungeon_status.movement_frames_left > 0)
            return;
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (action->actor.action_phase >= PLAYER_HOP_HIGH_BEGIN) {
            g_dungeon_status.movement_frames_left = 1;
            action->actor.action_phase++;
            return;
        }
        if (action->trap_index >= 0) {
            begin_player_trap_trigger(action, motion, sprite, actor);
            return;
        }
        action->actor.action_callback.player_handler = handle_player_frog_input;
        return;
    case PLAYER_HOP_HIGH_LAND:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            g_dungeon_status.movement_frames_left = 0;
            if (action->trap_index >= 0) {
                begin_player_trap_trigger(action, motion, sprite, actor);
                return;
            }
            action->actor.action_callback.player_handler = handle_player_frog_input;
        }
        return;
    default:
        return;
    }
}

/* Starts the frog's attack: aims it, records it and makes Koh the active actor.
 * BUG: a confused Koh turns at random for the aim and once more here for the leap, so the frog can leap one way while
 * a monster in the other direction, that of the aim, loses hit points. */
s16 begin_player_frog_attack(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    body->action_state_flags |= PLAYER_ATTACK_JOINABLE;
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    if (actor->creature.state_flags & ACTOR_CONFUSED) {
        actor->creature.facing += generate_random_value() & ANGLE_OCTANT_MASK;
    }
    body->action_id = PLAYER_STATE_FROG_ATTACK;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    g_dungeon_status.active_actor = actor;
    body->action_data.halves.high = 0;
    advance_party_turn_fractions(actor->creature.next_actor_header);
    append_packed_action_record(actor, LOG_ACTION_ATTACK, 0, 0);
    if (check_fast_turn_allowed() != 0) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    return 0;
}

/* Runs the player's frog attack: a leap forward, a weak strike (none for a special attack) and the return to the tile
 * center, then returns control. */
void update_player_frog_attack(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 dir_offset;
    s32 dir_y;
    ActorRecord *target;

    switch (player->actor.action_phase) {
    case FROG_ATTACK_LEAP:
        start_camera_tracking_if_near(NODE_HEADER(actor), motion, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        sprite->frameTable = player_frog_jump_direction_frames;
        select_sprite_source_entry(sprite,
                                   player_frog_jump_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        dir_offset = FACING_DIRECTION(actor->creature.facing);
        motion->velocity_x.v = (dir_step_x[dir_offset] << 17);
        dir_y = dir_step_y[dir_offset];
        motion->velocity_z.v = WORLD_UNITS(-81) / 4;
        motion->velocity_y.v = (dir_y << 17);
        player->actor.action_timer = 3;
        player->actor.action_state_flags &= ~ACTION_NO_GRAVITY;
        player->actor.action_phase++;
        return;
    case FROG_ATTACK_STRIKE:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            player->actor.action_timer = 0;
        } else {
            player->actor.action_timer--;
        }
        if (player->actor.action_timer == 0) {
            if (player->special_attack == PLAYER_ATTACK_NORMAL) {
                actor->creature.attack_power = 1;
                if (resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing,
                                                      ATTACK_ADJACENT_TILE) == NULL) {
                    target = actor->creature.target;
                    if (target != NULL) {
                        actor->creature.target = NULL;
                        target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
                        NODE_HEADER(target)->sprite->color.word = COLOR_NEUTRAL;
                    }
                }
            }
        }
        if (player->actor.action_timer <= 0) {
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                sprite->frameTable = player_frog_direction_frames;
                select_sprite_source_entry(sprite,
                                           player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
                player->actor.action_phase++;
            }
        }
    /* fallthrough */
    case FROG_ATTACK_LAND:
        if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite->frameTable = player_frog_direction_frames;
        select_sprite_source_entry(sprite,
                                   player_frog_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        player->actor.action_phase = FROG_ATTACK_RECOVER;
        return;
    case FROG_ATTACK_RECOVER:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_z.v = 0;
        player->actor.action_timer = 2;
        motion->velocity_x.v =
            (s32)(distance_to_tile_center(sprite->tile_x, motion->x.w.i) * 0x10000U) / player->actor.action_timer;
        motion->velocity_y.v =
            (s32)(distance_to_tile_center(sprite->tile_y, motion->y.w.i) * 0x10000U) / player->actor.action_timer;
        player->actor.action_phase++;
        return;
    case FROG_ATTACK_RETURN:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0 && !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        player->actor.action_callback.player_handler = &handle_player_frog_input;
        g_dungeon_status.active_actor = NULL;
        player->actor.action_timer = 0;
        return;
    }
}
