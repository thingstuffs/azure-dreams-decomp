#include "shared/actor_property_flags.h"

struct ObjectPosition;
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/effect.h"
#include "dungeon/effect/object.h"
#include "dungeon/level.h"
#include "dungeon/effect/state.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/effect/screen.h"
#include "dungeon/player/attack_frame_data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/audio_commands.h"
#include "shared/spell_ids.h"
#include "dungeon/player.h"

/* ActorRecord.action_phase of ACTOR_STATE_ATTACK for the player. */
enum PlayerAttackPhase {
    PLAYER_ATTACK_BEGIN = 0, /* clear the element of the attack */
    PLAYER_ATTACK_CLOSE_JOINING = 1, /* Set the attack frames for a pending join. At 2 (U-Boat surfacing)
                                     * or above, wait without clearing PLAYER_ATTACK_JOINABLE.
                                     * At 0 or 1, clear it and advance. */
    PLAYER_ATTACK_WAIT_FAMILIAR = 2, /* wait until the joining familiar is ready, then move the camera to the player
                                      * and set the next frames */
    PLAYER_ATTACK_LEAP = 3, /* wait for the end of the frames, then leap toward the tile ahead */
    PLAYER_ATTACK_WIND_UP = 4, /* wait for the end of the frames, then wind up */
    PLAYER_ATTACK_CHOOSE = 5, /* wait for the end of the frames; with an attack spell go on, else go to DELAY */
    PLAYER_ATTACK_HOLD_FOR_SPELL = 6, /* hang in the air until the ticks end, then strike with the spell */
    PLAYER_ATTACK_STRIKE = 7, /* when the ticks end, strike (a special attack only signals its target); go on when
                               * the timer has expired and at least one condition holds (animation done, sprite offscreen or player on ground) */
    PLAYER_ATTACK_LAND = 8, /* wait for the ground */
    PLAYER_ATTACK_RECOVER = 9, /* wait for the end of the frames, then start back to the tile centre */
    PLAYER_ATTACK_RETURN = 10, /* glide back for two ticks (off screen at once), give control back */
    PLAYER_ATTACK_DELAY = 15, /* wait four ticks (off screen go on at once), then strike without a spell */
};

/* Advances the attack and mixing sequence, resetting element flags at its start and finish. */
void advance_actor_attack_sequence(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    u8 *windup_animations;
    u8 *attack_animations;
    u8 *spell_strike_frames;
    s32 sound_id;
    s32 vertical_velocity;
    s32 launch_direction;
    s32 resume_direction;
    s16 mix_delay;

    switch (player->actor.action_phase) {
    case PLAYER_ATTACK_BEGIN:
        actor->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
        player->actor.action_phase++;
        attack_spell_used_flag[0] = 0;
        return;
    case PLAYER_ATTACK_CLOSE_JOINING:
        if ((unsigned short)player->actor.action_data.halves.high != 0) {
            sprite->frameTable = actor_attack_frames;
            set_sprite_animation_frame(sprite, actor_attack_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            player->action_frames = NULL;
            if (player->actor.action_data.halves.high >= 2U) {
                return;
            }
        } else {
            player->trail_sprite_source = NULL;
        }
        player->actor.action_state_flags &= ~PLAYER_ATTACK_JOINABLE;
        player->actor.action_phase++;
    /* fallthrough */
    case PLAYER_ATTACK_WAIT_FAMILIAR:
        if ((unsigned short)player->actor.action_data.halves.high == 0) {
            start_camera_tracking_if_near(NODE_HEADER(actor), motion, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
            sprite->frameTable = player_attack_target_select_direction_frames;
            set_sprite_animation_frame(
                sprite, player_attack_target_select_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                PLAYER_SPRITE_SLOT);
            player->action_frames = NULL;
            player->actor.action_phase++;
            return;
        }
        break;
    case PLAYER_ATTACK_LEAP:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *next_animations;

            launch_direction = FACING_DIRECTION(actor->creature.facing);
            motion->velocity_x.v = (dir_step_x[launch_direction] << 17);
            motion->velocity_y.v = (dir_step_y[launch_direction] << 17);
            motion->velocity_z.v = WORLD_UNITS(-81) / 4;
            sprite->frameTable = player_attack_leap_direction_frames;
            set_sprite_animation_frame(sprite,
                                       player_attack_leap_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);

            if (actor->creature.weapon != NULL) {
                next_animations = player_attack_frame_groups;
            } else {
                next_animations = player_unarmed_attack_frames;
            }
            player->action_frames = next_animations;
            player->actor.action_state_flags &= ~ACTION_NO_GRAVITY;
            player->actor.action_phase++;
            return;
        }
        break;
    case PLAYER_ATTACK_WIND_UP:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *strike_frames;

            windup_animations = player->action_frames;
            sprite->frameTable = windup_animations;
            set_sprite_animation_frame(sprite, windup_animations[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);

            if (actor->creature.weapon != NULL) {
                strike_frames = player_attack_strike_direction_frames;
            } else {
                strike_frames = player_attack_strike_alt_direction_frames;
            }
            player->action_frames = strike_frames;
            player->actor.action_phase++;
            return;
        }
        break;
    case PLAYER_ATTACK_CHOOSE:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            if (player->actor.tail.player.attack_spell_id != SPELL_NONE) {
                attack_spell_used_flag[0] = 1;
                player->actor.action_phase++;
                return;
            }
            player->actor.action_timer = 4;
            player->actor.action_phase += PLAYER_ATTACK_DELAY - PLAYER_ATTACK_CHOOSE;
            return;
        }
        break;
    case PLAYER_ATTACK_DELAY:
        player->actor.action_timer--;
        if ((player->actor.action_timer <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            sound_id = AUDIO_SWING_FIST;
            if (actor->creature.weapon != NULL) {
                sound_id = AUDIO_SWING_WEAPON;
            }
            play_sound_if_enabled(sound_id);
            attack_animations = player->action_frames;
            sprite->frameTable = attack_animations;
            set_sprite_animation_frame(sprite, attack_animations[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            player->action_frames = player_attack_start_frames;
            player->actor.action_timer = 2;
            player->actor.action_phase = PLAYER_ATTACK_STRIKE;
            return;
        }
        break;
    case PLAYER_ATTACK_HOLD_FOR_SPELL:
        sprite->flags |= SPRITE_ANIM_PAUSED;
        player->actor.action_state_flags |= ACTION_NO_GRAVITY;
        vertical_velocity = motion->velocity_z.v;
        motion->velocity_x.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_z.v = 0;
        mix_delay = --player->actor.action_timer;
        attack_saved_velocity_z[0] = vertical_velocity;
        if (mix_delay < 0) {
            resume_direction = FACING_DIRECTION(actor->creature.facing);
            motion->velocity_x.v = (dir_step_x[resume_direction] << 17);
            motion->velocity_y.v = (dir_step_y[resume_direction] << 17);
            motion->velocity_z.v = vertical_velocity;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            player->actor.action_timer = 4;
            player->actor.action_state_flags &= ~ACTION_NO_GRAVITY;
            player->actor.action_phase++;
            create_oriented_offset_effect(NODE_HEADER(player), player->trail_sprite_source, 64);
            spell_strike_frames = player->action_frames;
            sprite->frameTable = spell_strike_frames;
            set_sprite_animation_frame(sprite, spell_strike_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            player->action_frames = player_attack_start_frames;
            apply_spell_element_bonus(player->actor.tail.player.attack_spell_id, actor->creature.target, actor);
            return;
        }
        break;
    case PLAYER_ATTACK_STRIKE:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            player->actor.action_timer = 0;
        } else {
            player->actor.action_timer--;
        }
        if (player->actor.action_timer == 0) {
            if (player->special_attack == PLAYER_ATTACK_NORMAL) {
                ActorRecord *attack_target;

                attack_target = resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing,
                                                                  ATTACK_ADJACENT_TILE);
                if (attack_target != NULL) {
                    apply_weapon_hit_effects(player->actor.tail.player.attack_spell_id, attack_target, actor);
                    player->actor.tail.player.attack_spell_id = SPELL_NONE;
                } else {
                    attack_target = actor->creature.target;
                    if (attack_target != NULL) {
                        actor->creature.target = NULL;
                        attack_target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
                        NODE_HEADER(attack_target)->sprite->color.word = COLOR_NEUTRAL;
                    }
                }
            } else {
                ActorRecord *special_target;

                special_target = actor->creature.target;
                if (special_target != NULL) {
                    special_target->creature.property_flags |= ACTOR_ATTACK_ARRIVED;
                }
            }
        }
        if ((player->actor.action_timer <= 0) &&
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->frameTable = player_attack_start_frames;
            set_sprite_animation_frame(sprite, player_attack_start_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            player->action_frames = player_attack_followup_frames;
            player->actor.action_phase++;
        }
                /* fallthrough */
    case PLAYER_ATTACK_LAND:
        if (player->actor.action_work.player.input_flags & PLAYER_ON_GROUND) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            if (player->actor.tail.player.attack_spell_id != SPELL_NONE) {
                player->actor.tail.player.attack_spell_id = SPELL_NONE;
            }
            if (player->actor.action_timer <= 0) {
                sprite->frameTable = player_attack_followup_frames;
                set_sprite_animation_frame(sprite,
                                           player_attack_followup_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                           PLAYER_SPRITE_SLOT);
                player->action_frames = player_attack_frames;
                player->actor.action_phase = PLAYER_ATTACK_RECOVER;
                return;
            }
        }
        break;
    case PLAYER_ATTACK_RECOVER:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            motion->velocity_z.v = 0;
            sprite->frameTable = player_attack_frames;
            set_sprite_animation_frame(sprite, player_attack_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            player->actor.action_timer = 2;
            motion->velocity_x.v = WORLD_UNITS(distance_to_tile_center(sprite->tile_x, motion->x.w.i)) /
                                   player->actor.action_timer;
            motion->velocity_y.v = WORLD_UNITS(distance_to_tile_center(sprite->tile_y, motion->y.w.i)) /
                                   player->actor.action_timer;
            player->actor.action_phase++;
            return;
        }
        break;
    case PLAYER_ATTACK_RETURN: {
        DungeonGlobalStatus *dungeon_status;
        s32 clear_element_mask;
        s32 spell_used;
        player->actor.action_timer--;
        if ((player->actor.action_timer <= 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = player_attack_end_direction_frames;
            set_sprite_animation_frame(sprite,
                                       player_attack_end_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            dungeon_status = &g_dungeon_status;
            clear_element_mask = ~ACTOR_ELEMENT_MASK;
            dungeon_status->flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            player->actor.action_callback.player_handler = handle_player_input;
            spell_used = attack_spell_used_flag[0];
            actor->creature.property_flags &= clear_element_mask;
            if (spell_used == 0) {
                dungeon_status->active_actor = NULL;
            }
            player->actor.action_timer = 0;
        }
        break;
    }
    default:
        break;
    }
}
