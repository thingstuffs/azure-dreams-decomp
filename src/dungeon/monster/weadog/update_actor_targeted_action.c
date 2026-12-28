#include "dungeon/monster/weadog_frames.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/weadog.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum WeadogSpellPhase {
    WEADOG_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    WEADOG_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    WEADOG_SPELL_RELEASE = 2, /* hold the pose, let the spell go when two ticks are left; off screen let it go at once */
    WEADOG_SPELL_START_HOLD = 3, /* set 20 ticks and go on at once */
    WEADOG_SPELL_FINISH = 4, /* end the pose after 20 ticks or with the spell; give control back when the spell has ended */
};

/* Updates an actor action through targeting, particle effects, and recovery. */
/* Starts a targeted spell, emits three randomly colored offset effects per casting tick, then restores
 * idle and status. */
void update_weadog_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 use_player_target;
    s32 particle_count;
    s32 offset_z;
    s32 direction;
    s32 action_kind;
    ActorRecord *target_owner;
    SpriteFrameState *target_sprite;
    s32 particle_zero;
    s32 particle_color;
    s32 offset_x;
    s32 offset_y;
    u16 sprite_flags;
    u16 raw_kind;
    u8 state;
    ActorAbility *ability;
    ObjectNodeHeader *particle_origin;

    state = body->action_phase;
    use_player_target = 0;
    switch (state) {
    case WEADOG_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            raw_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (raw_kind) {
            case TURN_ACTION_COMBINED_3:
                use_player_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                use_player_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                use_player_target = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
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

            direction = body->action_state_flags;
            direction &= ~ACTION_SPELL_RELEASED;
            body->action_state_flags = direction;
            direction = use_player_target;
            if (direction != 0) {
                u8 facing;

                target_owner = primary_actor_record;
                actor->creature.target = target_owner;

                target_sprite = NODE_HEADER(target_owner)->sprite;
                facing = target_sprite->tile_x;
                actor->creature.target_tile_x = facing;
                facing = target_sprite->tile_y;
                actor->creature.target_tile_y = facing;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                target_owner = actor->creature.target;
                if (target_owner != 0) {
                    u8 facing;

                    target_sprite = NODE_HEADER(target_owner)->sprite;
                    facing = target_sprite->tile_x;
                    actor->creature.target_tile_x = facing;
                    facing = target_sprite->tile_y;
                    actor->creature.target_tile_y = facing;
                }
            } else {

                actor->creature.target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->creature.facing,
                    SPELL_CAST_SCAN_TILES);

                actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
                actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
            }

            if (create_actor_spell_effect(actor, ability, use_player_target, &body->action_state_flags) == 0) {
                return;
            }
            body->action_phase++;
            return;

        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_monster_actions_with_special;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case WEADOG_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);

    /* fallthrough */
    case WEADOG_SPELL_RELEASE:
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase++;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            return;
        }

        if ((sprite->frame_index == 2) && (sprite_flags & SPRITE_ANIM_STEPPED)) {
            sprite->flags = sprite_flags | SPRITE_ANIM_PAUSED;
            body->action_timer = 0x16;
        }
        if (sprite->frame_index < 2) {
            return;
        }

        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            body->action_phase++;
        }
        if (body->action_timer == 2) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        if (body->action_timer < 0xA) {
            return;
        }

        particle_count = 0;
        do {
            particle_count++;
            offset_x = (s16)((rand() & 0x3F) - 0x20);
            offset_y = (s16)((rand() & 0x3F) - 0x20);
            offset_z = rand();
            particle_origin = NODE_HEADER(body);
            particle_zero = 0;
            particle_color = 0xC0C0C0;
            offset_z = (offset_z & 0x3F) - 0x20;
            create_random_color_offset_effect(
                particle_origin,
                particle_zero,
                particle_color,
                (body->action_timer - 2),
                offset_x,
                offset_y,
                offset_z);
            if ((u32)(particle_count & 0xFFFF) >= 3U) {
                return;
            }
        } while (1);

    case WEADOG_SPELL_START_HOLD:
        body->action_timer = 0x14;
        body->action_phase++;

    /* fallthrough */
    case WEADOG_SPELL_FINISH:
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

        if (sprite->frameTable != weadog_idle_direction_frames) {
            sprite->frameTable = weadog_idle_direction_frames;
            direction = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, weadog_idle_direction_frames[direction], 0);
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_monster_actions_with_special;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    }
}
