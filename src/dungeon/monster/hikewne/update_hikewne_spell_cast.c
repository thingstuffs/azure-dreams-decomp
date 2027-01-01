#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/audio_commands.h"
#include "dungeon/monster/hikewne.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "shared/def_table.h"
#include "shared/spell_ids.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/monster/hikewne_frames.h"
#include "shared/actor_action_flags.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. The spells 0x2E to 0x30 cast alone take the phases from 0x10 on. */
enum HikewneSpellPhase {
    HIKEWNE_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    HIKEWNE_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    HIKEWNE_SPELL_PAUSE = 2, /* wait nine ticks; off screen go on at once */
    HIKEWNE_SPELL_WAIT_BOB_END = 3, /* advance when the integer bob offset is zero, on tick 16 or immediately off screen */
    HIKEWNE_SPELL_SWING = 4, /* swing with a trail for four ticks or until the frames end */
    HIKEWNE_SPELL_HOLD = 5, /* hold the pose until eleven ticks after the start of the swing; off screen go on at once */
    HIKEWNE_SPELL_RELEASE = 6, /* let the spell go */
    HIKEWNE_SPELL_PLAY_OUT = 7, /* play the frames to their end */
    HIKEWNE_SPELL_FINISH = 8, /* wait until the spell has ended, then give control back */
    HIKEWNE_SPELL_ALONE_WAIT_CD = 0x10, /* wait until the CD queue is empty */
    HIKEWNE_SPELL_ALONE_PAUSE = 0x11, /* wait nine ticks; off screen go on at once */
    HIKEWNE_SPELL_ALONE_WAIT_BOB_END = 0x12, /* advance when the integer bob offset is zero, on tick 16 or immediately off screen */
    HIKEWNE_SPELL_ALONE_SWING = 0x13, /* swing with a trail for three ticks or until the frames end */
    HIKEWNE_SPELL_ALONE_RELEASE = 0x14, /* hold the pose until eleven ticks after the start of the swing (off screen go on at once), then let the spell go */
    HIKEWNE_SPELL_ALONE_PLAY_OUT = 0x15, /* play the frames to their end */
    HIKEWNE_SPELL_ALONE_REST = 0x16, /* wait six ticks in the next frames */
    HIKEWNE_SPELL_ALONE_END = 0x17, /* go on with RELEASE */
};

/* Starts a targeted spell, waits for loading, emits directional effects, and restores the actor after
 * either sequence. */
void update_hikewne_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    ActorAbility *ability;
    s16 combined_cast;
    ActorRecord *target;
    SpriteFrameState *target_sprite;

    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case HIKEWNE_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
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
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            if (combined_cast != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != NULL) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 target_x;
                    s32 target_y;

                    target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    actor->creature.target = target;
                    target_x = abs(actor->creature.target_tile_x);
                    target_y = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = target_x;
                    actor->creature.target_tile_y = target_y;
                }
            }

            if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) == NULL) {
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            if (ability->id < SPELL_DARK_WAVE || ability->id > SPELL_DARK_WAVE_3) {
                return;
            }
            if (combined_cast == SPELL_CAST_COMBINED) {
                return;
            }
            body->action_phase = HIKEWNE_SPELL_ALONE_WAIT_CD;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_hikewne_turn;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case HIKEWNE_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case HIKEWNE_SPELL_PAUSE:
        if (body->action_timer++ < 8) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_WAIT_BOB_END:
        if (body->action_work.parts.high != 0) {
            if (body->action_timer++ < 15) {
                if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                    return;
                }
            }
        }
        body->action_timer = 0;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        SELECT_VIEW_FRAMES(sprite, hikewne_spell_swing_direction_frames, actor->creature.facing);
        return;

    case HIKEWNE_SPELL_SWING:
        create_tracking_fade_sprite(body, position, sprite, actor);

        if (body->action_timer++ < 3) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_HOLD:
        sprite->flags |= SPRITE_ANIM_PAUSED;

        if (body->action_timer++ < 10) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        body->action_timer = 0;
        body->action_phase++;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        return;

    case HIKEWNE_SPELL_RELEASE:
        body->action_timer = 0;
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_PLAY_OUT:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_phase++;
        if (sprite->frameTable == hikewne_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, hikewne_direction_frames, actor->creature.facing);
        body->action_count = 0;
        body->height_offset.w.i = HOVER_HEIGHT;
        return;

    case HIKEWNE_SPELL_FINISH:
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_hikewne_turn;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;

    case HIKEWNE_SPELL_ALONE_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case HIKEWNE_SPELL_ALONE_PAUSE:
        if (body->action_timer++ < 8 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_ALONE_WAIT_BOB_END:
        if (body->action_work.parts.high != 0) {
            if (body->action_timer++ < 15 &&
                !(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        body->action_timer = 0;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        SELECT_VIEW_FRAMES(sprite, hikewne_spell_swing_direction_frames, actor->creature.facing);
        return;

    case HIKEWNE_SPELL_ALONE_SWING:
        create_tracking_fade_sprite(body, position, sprite, actor);

        if (body->action_timer++ < 2 &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_ALONE_RELEASE:
        sprite->flags |= SPRITE_ANIM_PAUSED;
        if (body->action_timer < 5) {
            create_tracking_fade_sprite(body, position, sprite, actor);
        }

        if (body->action_timer++ < 10 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        return;

    case HIKEWNE_SPELL_ALONE_PLAY_OUT:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;

        SELECT_VIEW_FRAMES(sprite, hikewne_solo_spell_recovery_direction_frames, actor->creature.facing);
        return;

    case HIKEWNE_SPELL_ALONE_REST:
        if (body->action_timer++ < 5) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_ALONE_END:
        body->action_timer = 0;
        body->action_phase = HIKEWNE_SPELL_RELEASE;
        return;
    default:
        return;
    }
}
