#include "shared/item_ids.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/troll.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "sdk/libc.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "shared/spell_ids.h"

/* Starts a targeted Troll spell, emits ten particles per casting tick and a flash, then restores the
 * current item's idle frames. */
void update_troll_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    SpriteFrameState *target_sprite;
    s32 combined_cast;
    ActorAbility *ability;
    ActorRecord *target;
    s16 *flash_radius;
    s32 step;
    s16 *primary_action_counter;

    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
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
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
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
                target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->creature.facing,
                    SPELL_CAST_SCAN_TILES);
                actor->creature.target = target;
                actor->creature.target_tile_x =
                    abs(actor->creature.target_tile_x);
                actor->creature.target_tile_y =
                    abs(actor->creature.target_tile_y);
            }

            if (create_actor_spell_effect(actor, ability, combined_cast,
                                          &body->action_state_flags) == NULL) {
                return;
            }
            body->action_timer = 22;
            body->tail.scratch.troll.flash_radius = 14;
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        dungeon_status_active_actor_alias = NULL;
        /* BYTES: Written straight to the counter, the code differs. */
        primary_action_counter = &primary_actor_record->action_data.halves.high;
        (*primary_action_counter)--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_troll_turn;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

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
        flash_radius = &body->tail.scratch.troll.flash_radius;
        if (!(body->action_timer & 1) && *flash_radius != 0) {
            (*flash_radius)--;
        }
        for (step = 0; step < 10; step++) {
            spawn_random_color_burst_particle(body, position, sprite, actor);
        }

        if (body->action_timer == 22) {
            spawn_growing_rotating_flash(body, position, sprite);
        }
        body->action_timer--;
        if (body->action_timer > 0 &&
            !(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_phase++;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (dungeon_status_active_actor_alias == NULL) {
            body->action_timer = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        switch (actor->creature.carried_item.subtype) {
        case ITEM_TROLL_SWORD:
            if (sprite->frameTable != troll_sword_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_sword_idle_direction_frames, actor->creature.facing);
            }
            break;
        case ITEM_HAMMER:
            if (sprite->frameTable != troll_hammer_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_hammer_idle_direction_frames, actor->creature.facing);
            }
            break;
        case ITEM_BOW_GUN:
            if (sprite->frameTable != troll_bow_gun_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, troll_bow_gun_idle_direction_frames, actor->creature.facing);
            }
            break;
        }
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_troll_turn;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;
    default:
        break;
    }
}
