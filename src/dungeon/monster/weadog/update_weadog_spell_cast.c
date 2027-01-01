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
#include "shared/spell_ids.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum WeadogSpellPhase {
    WEADOG_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    WEADOG_SPELL_WAIT_CD = 1, /* wait until the CD queue is empty */
    WEADOG_SPELL_RELEASE = 2, /* hold the pose, let the spell go when two ticks are left; off screen let it go at once */
    WEADOG_SPELL_START_HOLD = 3, /* set 20 ticks and go on at once */
    /* Unpause after 20 ticks or when the action slot clears. Return control only with a free slot
     * and a looped, ended or offscreen animation. */
    WEADOG_SPELL_FINISH = 4,
};

/* During Weadog's spell, emit three randomly colored, offset effects per visible charge tick while the decremented
 * timer is at least ten. Restore idle frames and advance status timers afterward. */
void update_weadog_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s16 combined_cast;
    u16 particle_count;
    s32 offset_z;
    s32 action_kind;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    s32 offset_x;
    s32 offset_y;
    u16 sprite_flags;
    u16 raw_kind;
    ActorAbility *ability;

    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case WEADOG_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            raw_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (raw_kind) {
            case TURN_ACTION_COMBINED_3:
                combined_cast = SPELL_CAST_COMBINED;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                combined_cast = SPELL_CAST_COMBINED;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                combined_cast = SPELL_CAST_COMBINED;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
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
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                target = actor->creature.target;
                if (target != NULL) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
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

            if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) == NULL) {
                return;
            }
            body->action_phase++;
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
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
            body->action_timer = 22;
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
        if (body->action_timer < 10) {
            return;
        }

        particle_count = 0;
        do {
            particle_count++;
            offset_x = (s16)((rand() & 0x3F) - 0x20);
            offset_y = (s16)((rand() & 0x3F) - 0x20);
            offset_z = (rand() & 0x3F) - 0x20;
            create_random_color_offset_effect(
                NODE_HEADER(body),
                0,
                0xC0C0C0,
                body->action_timer - 2,
                offset_x,
                offset_y,
                offset_z);
        } while (particle_count < 3);
        return;

    case WEADOG_SPELL_START_HOLD:
        body->action_timer = 20;
        body->action_phase++;

    /* fallthrough */
    case WEADOG_SPELL_FINISH:
        if (g_dungeon_status.active_actor == NULL) {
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

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        if (sprite->frameTable != weadog_idle_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, weadog_idle_direction_frames, actor->creature.facing);
        }
        if (g_dungeon_status.active_actor != NULL) {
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
