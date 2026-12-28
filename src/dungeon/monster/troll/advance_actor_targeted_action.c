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


/* Updates an actor's action state, target coordinates, animation, and completion. */
/* Starts a targeted Troll spell, emits ten particles per casting tick and a flash, then restores the
 * current item's idle frames. */
void update_troll_spell_cast(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteFrameState *target_sprite;
    s32 state;
    s32 use_player_target;
    s32 kind;
    ActorAbility *ability;
    ActorRecord *target;
    s16 *flash_ticks;
    s32 step;
    u8 *anim_table;
    void *current_anim;
    DungeonGlobalStatus *control;

    state = body->action_phase;
    use_player_target = 0;
    switch (state) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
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
            kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind) {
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
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (use_player_target != 0) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                target = actor->creature.target;
                if (target != 0) {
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

            if (create_actor_spell_effect(actor, ability, use_player_target,
                &body->action_state_flags) == 0) {
                return;
            }
            body->action_timer = 0x16;
            body->tail.scratch.troll.flash_radius = 0xE;
            body->action_phase++;
            return;
        }

        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);
        dungeon_status_active_actor_alias = 0;
        {
            s16 *counter = &primary_actor_record->action_data.halves.high;
            (*counter)--;
        }
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = update_troll_behavior;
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
        step = 0;
        flash_ticks = &body->tail.scratch.troll.flash_radius;
        if (!(body->action_timer & 1) && *flash_ticks != 0) {
            (*flash_ticks)--;
        }
        for (step = 0; step < 10; step++) {
            spawn_random_color_burst_particle(body, transform, sprite, actor);
        }

        if (body->action_timer == 0x16) {
            spawn_growing_rotating_flash(body, transform, sprite);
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
        if (dungeon_status_active_actor_alias == 0) {
            body->action_timer = 0;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        set_record_integer_tile_center(transform, sprite->tile_x, sprite->tile_y);

        kind = actor->creature.carried_item.subtype;
        switch (kind) {
        case ITEM_TROLL_SWORD:
            current_anim = sprite->frameTable;
            anim_table = troll_form_13_idle_direction_frames;
            if (current_anim != anim_table) {
                SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            }

            control = &g_dungeon_status;
            break;
        case ITEM_HAMMER:
            current_anim = sprite->frameTable;
            anim_table = troll_form_14_idle_direction_frames;
            if (current_anim != anim_table) {
                SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            }

            control = &g_dungeon_status;
            break;
        case ITEM_BOW_GUN:
            current_anim = sprite->frameTable;
            anim_table = troll_ranged_form_idle_direction_frames;
            if (current_anim != anim_table) {
                SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            }

            control = &g_dungeon_status;
            break;
        default:
            control = &g_dungeon_status;
            break;
        }
        if (control->active_actor != 0) {
            return;
        }
        control->activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_troll_behavior;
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
