#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/baloon_frames.h"
#include "shared/audio_commands.h"
#include "dungeon/monster/baloon.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/spell_ids.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum BaloonSpellPhase {
    BALOON_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    BALOON_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    BALOON_SPELL_START_SINKING = 2, /* let gravity work */
    BALOON_SPELL_SINK = 3, /* wait until it is on the ground; off screen let the spell go and go to FINISH */
    BALOON_SPELL_RELEASE = 4, /* wait 13 ticks or until the frames end, then let the spell go */
    BALOON_SPELL_BLOW = 5, /* hold the pose and blow particles; the end of the spell or of the frames cuts it short */
    BALOON_SPELL_RISE = 6, /* rise again */
    BALOON_SPELL_FINISH = 7, /* once the animation ends or is off screen, restore the hover pose, then give control
                              * back when no actor is active */
};

static __inline__ void spawn_baloon_spell_burst(ActorRecord *body, ActorRecord *actor) {
    s16 effect_count;

    for (effect_count = 0; effect_count < 3; effect_count++) {
        spawn_angled_random_velocity_effect(NODE_HEADER(body), actor->creature.facing, 0xE0E0E0);
    }
}

/* Starts a targeted spell, settles to ground height, emits forward and surrounding particles, then
 * restores its hover. */
void update_baloon_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    ActorAbility *ability;
    s16 is_combined;
    s16 effect_count;
    ActorRecord *target;
    s16 floor_height;

    is_combined = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case BALOON_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            case TURN_ACTION_UNUSED:
            default:
                ability = NULL;
                break;
            }
        } else {
            s32 action_code;

            action_code = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_code) {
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

        if (ability->id != SPELL_NONE) {
            SpriteFrameState *target_sprite;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            if (is_combined != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 spell_id = ability->id;
                if (spell_definitions[spell_id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != NULL) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 target_x;
                    s32 target_y;

                    actor->creature.target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    target_x = abs(actor->creature.target_tile_x);
                    target_y = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = target_x;
                    actor->creature.target_tile_y = target_y;
                }
            }

            if (create_actor_spell_effect(actor, ability, is_combined,
                                          &body->action_state_flags) == NULL) {
                return;
            }
            body->action_phase++;
            return;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            g_dungeon_status.active_actor = NULL;
            primary_actor_record->action_data.halves.high--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_callback.handler = update_baloon_turn;
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }

    case BALOON_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);

    /* fallthrough */
    case BALOON_SPELL_START_SINKING:
        body->action_phase++;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

    /* fallthrough */
    case BALOON_SPELL_SINK:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = BALOON_SPELL_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            return;
        }

        floor_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        if ((body->height_offset.parts.high -
             (s16)(floor_height - actor->creature.ground_height)) != 0) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        SELECT_VIEW_FRAMES(sprite, baloon_spell_direction_frames, actor->creature.facing);
        return;

    case BALOON_SPELL_RELEASE:
        if (body->action_timer++ < 12 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_timer = 18;
        body->action_phase++;
        spawn_baloon_spell_burst(body, actor);
        return;

    case BALOON_SPELL_BLOW:
        if (g_dungeon_status.active_actor == NULL) {
            body->action_timer = 0;
        }
        if (body->action_timer >= 10) {
            spawn_baloon_spell_burst(body, actor);
        }
        if (body->action_timer >= 10 && body->action_timer <= 16) {
            s16 angle;

            for (angle = 0; angle < ANGLE_FULL_TURN; angle += ANGLE_STEP) {
                if (angle != actor->creature.facing) {
                    for (effect_count = 0; effect_count <= 0; effect_count++) {
                        spawn_directional_random_velocity_effect(NODE_HEADER(body), angle);
                    }
                }
            }
        }

        body->action_timer--;
        if (body->action_timer > 0 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 0;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        SELECT_VIEW_FRAMES(sprite, baloon_rise_direction_frames, actor->creature.facing);
        return;

    case BALOON_SPELL_RISE:
        if (body->height_offset.parts.high > HOVER_HEIGHT) {
            body->height_offset.parts.high -= 4;
            return;
        }
        body->action_phase++;

    /* fallthrough */
    case BALOON_SPELL_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != baloon_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, baloon_direction_frames, actor->creature.facing);
            body->action_count = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_HOVERING;
            body->height_offset.parts.high = HOVER_HEIGHT;
            sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        }

        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_baloon_turn;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    }
}
