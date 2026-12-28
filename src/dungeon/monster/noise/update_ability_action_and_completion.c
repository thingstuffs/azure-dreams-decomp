#include "shared/audio_commands.h"
#include "dungeon/monster/noise_frames.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/noise/move_fade_and_accelerate_effect.h"
#include "dungeon/actor/state_ids.h"


/* Updates an actor's ability action, effects, and completion state. */
/* Starts a targeted Noise spell, emits batches of ten offset particles during casting, then restores idle
 * and status. */
void update_ability_action_and_completion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 next_effect;
    s16 effect_count;
    s32 ability_id;
    s32 normal_ability;
    s16 use_player;
    ActorAbility *ability;
    s32 phase;
    ActorRecord *target;
    SpriteFrameState *target_sprite;

    phase = body->action_phase;
    use_player = 0;
    switch (phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            ability_id = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (ability_id) {
            case TURN_ACTION_COMBINED_3:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                use_player = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        } else {
            normal_ability = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (normal_ability) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        }
        if (ability->id != 0) {
            s32 player_target;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            player_target = use_player;
            if (player_target) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite =
                    NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 ability_kind;

                ability_kind = ability->id;
                if (spell_definitions[ability_kind].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != NULL) {
                        target_sprite =
                            NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    actor->creature.target = scan_actor_along_heading(actor, sprite->tile_x,
                                      sprite->tile_y,
                                      actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                    actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
                }
            }
            if (create_actor_spell_effect(actor, ability, use_player, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0x13;
            body->action_phase++;
            return;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            g_dungeon_status.active_actor = 0;
            primary_actor_record->action_data.halves.high--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_callback.handler = &update_noise_behavior;
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
    /* fallthrough */
    case ACTOR_HELD_SPELL_RELEASE:
        body->action_timer--;
        if (body->action_timer <= 0 || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            body->action_phase++;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 0xF;
        }
        if (body->action_timer < 9 || body->action_timer > 14) {
            return;
        }
        effect_count = 0;
        do {
            spawn_random_velocity_offset_effect(NODE_HEADER(body), 0, 0xC0C0, (rand() & 0xFF) | 0x80, 0, 0, 0);
            next_effect = effect_count + 1;
            effect_count = next_effect;
        } while (next_effect < 0xA);
        return;
    case ACTOR_HELD_SPELL_FINISH:
        if (g_dungeon_status.active_actor == 0) {
            body->action_timer = 0;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != noise_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, noise_direction_frames, actor->creature.facing);
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = &update_noise_behavior;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    }
}
