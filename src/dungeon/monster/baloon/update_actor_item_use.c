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





/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum BaloonSpellPhase {
    BALOON_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    BALOON_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    BALOON_SPELL_START_SINKING = 2, /* let gravity work */
    BALOON_SPELL_SINK = 3, /* wait until it is on the ground; off screen let the spell go and go to FINISH */
    BALOON_SPELL_RELEASE = 4, /* wait 13 ticks or until the frames end, then let the spell go */
    BALOON_SPELL_BLOW = 5, /* hold the pose and blow particles; the end of the spell or of the frames cuts it short */
    BALOON_SPELL_RISE = 6, /* rise again */
    BALOON_SPELL_FINISH = 7, /* wait until the spell has ended, then end the pose and give control back */
};

/* Updates the actor's item-use state, animation, and effects. */
/* Starts a targeted spell, settles to ground height, emits forward and surrounding particles, then
 * restores its hover. */
void update_baloon_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorAbility *ability;
    u32 stage;
    s32 flag;
    s16 effect_count;
    u32 state;
    ActorRecord *target;
    s16 floor_height;
    s16 timer;

    flag = 0;
    state = body->action_phase;
    switch (state) {
    case BALOON_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                flag = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                flag = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                flag = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            case TURN_ACTION_UNUSED:
            default:
                ability = 0;
                break;
            }
        } else {
            s32 action_kind;

            action_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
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
            u8 is_special;
            SpriteFrameState *target_sprite;

            body->action_state_flags &= ~ACTION_SPELL_RELEASED;

            is_special = flag;
            if (is_special != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id = ability->id;
                if (spell_definitions[item_id].aim == SPELL_AIM_TARGET) {
                    target = actor->creature.target;
                    if (target != 0) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->creature.target_tile_x = target_sprite->tile_x;
                        actor->creature.target_tile_y = target_sprite->tile_y;
                    }
                } else {
                    s32 dx;
                    s32 dy;

                    actor->creature.target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    dx = abs(actor->creature.target_tile_x);
                    dy = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = dx;
                    actor->creature.target_tile_y = dy;
                }
            }

            if (create_actor_spell_effect(actor, ability, flag,
                              &body->action_state_flags) == 0) {
                return;
            }
            body->action_phase++;
            return;
        } else {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            g_dungeon_status.active_actor = 0;
            primary_actor_record->action_data.halves.high--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_callback.handler = update_baloon_turn_action;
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
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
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

        floor_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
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
        timer = body->action_timer++;
        if (timer < 12 && !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_timer = 0x12;
        body->action_phase++;
        for (effect_count = 0; effect_count < 3; effect_count++) {
            spawn_angled_random_velocity_effect(NODE_HEADER(body),
                          actor->creature.facing, 0xE0E0E0);
        }
        return;

    case BALOON_SPELL_BLOW:
        if (g_dungeon_status.active_actor == 0) {
            body->action_timer = 0;
        }
        if (body->action_timer >= 10) {
            for (effect_count = 0; effect_count < 3; effect_count++) {
                spawn_angled_random_velocity_effect(NODE_HEADER(body),
                              actor->creature.facing, 0xE0E0E0);
            }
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
        state = body->action_state_flags;
        stage = body->action_phase;
        stage++;
        state |= ACTION_NO_GRAVITY;
        body->action_phase = stage;
        body->action_state_flags = state;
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
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != baloon_default_frames) {
            SELECT_VIEW_FRAMES(sprite, baloon_default_frames, actor->creature.facing);
            body->action_count = 0;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_HOVERING;
            body->height_offset.parts.high = HOVER_HEIGHT;
            sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        }

        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_baloon_turn_action;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    }
}
