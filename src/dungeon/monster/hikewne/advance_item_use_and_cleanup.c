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
    HIKEWNE_SPELL_WAIT_LANDING = 3, /* wait up to 16 ticks for the height to reach 0; off screen go on at once */
    HIKEWNE_SPELL_SWING = 4, /* swing with a trail for four ticks or until the frames end */
    HIKEWNE_SPELL_HOLD = 5, /* hold the pose until eleven ticks after the start of the swing; off screen go on at once */
    HIKEWNE_SPELL_RELEASE = 6, /* let the spell go */
    HIKEWNE_SPELL_PLAY_OUT = 7, /* play the frames to their end */
    HIKEWNE_SPELL_FINISH = 8, /* wait until the spell has ended, then give control back */
    HIKEWNE_SPELL_ALONE_WAIT_CD = 0x10, /* wait until the CD queue is empty */
    HIKEWNE_SPELL_ALONE_PAUSE = 0x11, /* wait nine ticks; off screen go on at once */
    HIKEWNE_SPELL_ALONE_WAIT_LANDING = 0x12, /* wait up to 16 ticks for the height to reach 0; off screen go on at once */
    HIKEWNE_SPELL_ALONE_SWING = 0x13, /* swing with a trail for three ticks or until the frames end */
    HIKEWNE_SPELL_ALONE_RELEASE = 0x14, /* hold the pose until eleven ticks after the start of the swing (off screen go on at once), then let the spell go */
    HIKEWNE_SPELL_ALONE_PLAY_OUT = 0x15, /* play the frames to their end */
    HIKEWNE_SPELL_ALONE_REST = 0x16, /* wait six ticks in the next frames */
    HIKEWNE_SPELL_ALONE_END = 0x17, /* go on with RELEASE */
};

/* Advance item use through effect activation, actor animation, and cleanup. */
/* Starts a targeted spell, waits for loading, emits directional effects, and restores the actor after
 * either sequence. */
void update_hikewne_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorAbility *ability;
    s16 is_special;
    s32 effect_special;
    ActorRecord *target;
    SpriteFrameState *linked;
    s16 timer_8;
    s16 timer_7;
    s16 timer_6;
    u8 *model;
    s16 timer_5;
    s16 timer_4;
    s16 timer_3;
    s16 timer_2;

    is_special = 0;
    switch (body->action_phase) {
    case HIKEWNE_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            s32 item_kind;

            item_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (item_kind) {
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
                ability = 0;
                break;
            }
        }

        if (ability->id != 0) {
            s32 special_target;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            special_target = is_special;
            if (special_target != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                linked = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = linked->tile_x;
                actor->creature.target_tile_y = linked->tile_y;
            } else {
                u8 effect_id;

                effect_id = ability->id;
                if (spell_definitions[effect_id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != 0) {
                        linked = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = linked->tile_x;
                        actor->creature.target_tile_y = linked->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    actor->creature.target = target;
                    dx = abs(actor->creature.target_tile_x);
                    dy = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = dx;
                    actor->creature.target_tile_y = dy;
                }
            }

            effect_special = is_special;
            if (create_actor_spell_effect(actor, ability, effect_special, &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            if (ability->id < 0x2E || ability->id > 0x30) {
                return;
            }
            if (effect_special == 1) {
                return;
            }
            body->action_phase = HIKEWNE_SPELL_ALONE_WAIT_CD;
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_hikewne_actor_behavior;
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
        timer_8 = body->action_timer++;
        if (timer_8 < 8) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        body->action_timer = 0; body->action_phase++;
        return;

    case HIKEWNE_SPELL_WAIT_LANDING:
        if (body->action_work.parts.high != 0) {
            s16 timer;

            timer = body->action_timer++;
            if (timer < 15) {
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
        create_tracking_fade_sprite(body, motion, sprite, actor);

        timer_7 = body->action_timer++;
        if (timer_7 < 3) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_HOLD:
        sprite->flags |= SPRITE_ANIM_PAUSED;

        timer_6 = body->action_timer++;
        if (timer_6 < 10) {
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
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        body->action_phase++;
        if (sprite->frameTable == hikewne_direction_frames) {
            return;
        }
        model = hikewne_direction_frames;

        SELECT_VIEW_FRAMES(sprite, model, actor->creature.facing);
        body->action_count = 0;
        body->height_offset.parts.high = HOVER_HEIGHT;
        return;

    case HIKEWNE_SPELL_FINISH:
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_hikewne_actor_behavior;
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
        timer_5 = body->action_timer++;
        if (timer_5 < 8 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0; body->action_phase++;
        return;

    case HIKEWNE_SPELL_ALONE_WAIT_LANDING:
        if (body->action_work.parts.high != 0) {
            s16 timer;

            timer = body->action_timer++;
            if (timer < 15 &&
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
        create_tracking_fade_sprite(body, motion, sprite, actor);

        timer_4 = body->action_timer++;
        if (timer_4 < 2 &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case HIKEWNE_SPELL_ALONE_RELEASE:
        sprite->flags |= SPRITE_ANIM_PAUSED;
        if (body->action_timer < 5) {
            create_tracking_fade_sprite(body, motion, sprite, actor);
        }

        timer_3 = body->action_timer++;
        if (timer_3 < 10 &&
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
        timer_2 = body->action_timer++;
        if (timer_2 < 5) {
            return;
        }
        body->action_timer = 0; body->action_phase++;
        return;

    case HIKEWNE_SPELL_ALONE_END:
        body->action_timer = 0;
        body->action_phase = HIKEWNE_SPELL_RELEASE;
        return;
    default:
        return;
    }

}
