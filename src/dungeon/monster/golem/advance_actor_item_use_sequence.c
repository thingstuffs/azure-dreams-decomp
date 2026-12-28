#include "dungeon/effect/screen.h"
#include "dungeon/monster/golem_frames.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor/callback.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/cd.h"
#include "shared/object_node.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/golem.h"
#include "dungeon/player/object.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"



/* Advances an actor's item-use sequence and resets its state when the action ends. */
void update_golem_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    ActorAbility *ability;
    s32 special_mode;
    s32 item_selector;
    s32 target_x;
    s32 target_y;
    ActorRecord *active_object;
    ActorRecord *copy_object;
    SpriteFrameState *target_sprite;
    DungeonGlobalStatus *action_status;
    s32 use_shared_object;

    special_mode = 0;
    switch (body->action_phase) {
    case ACTOR_LATE_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                special_mode = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                special_mode = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                special_mode = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = 0;
                break;
            }
        } else {
            item_selector = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (item_selector) {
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
            use_shared_object = (special_mode == 1);
            if (use_shared_object) {
                copy_object = primary_actor_record;
                actor->creature.target = copy_object;
                target_sprite = NODE_HEADER(copy_object)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                copy_object = actor->creature.target;
                if (copy_object != 0) {
                    target_sprite = NODE_HEADER(copy_object)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->creature.target = scan_actor_along_heading(actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->creature.facing, SPELL_CAST_SCAN_TILES);
                target_x = __builtin_abs(actor->creature.target_tile_x);
                target_y = __builtin_abs(actor->creature.target_tile_y);
                actor->creature.target_tile_x = target_x;
                actor->creature.target_tile_y = target_y;
            }
            if (create_actor_spell_effect(actor, ability, special_mode, &body->action_state_flags)) {
                create_actor_linked_effect(actor);
                body->action_phase++;
            }
            break;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            active_object = primary_actor_record;
            g_dungeon_status.active_actor = 0;
            active_object->action_data.halves.high--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_callback.handler = update_golem_actor_behavior;
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            break;
        }

    case ACTOR_LATE_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            break;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_LATE_SPELL_WAIT_FRAMES:
        if ((sprite->frame_index == 3 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            create_actor_animation_effect(body, position, sprite);
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_LATE_SPELL_FINISH:
        if ((sprite->frame_index == 4 &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 1;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }

        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != golem_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, golem_direction_frames, actor->creature.facing);
        }

        action_status = &g_dungeon_status;
        if (action_status->active_actor != 0) {
            break;
        }
        action_status->activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_golem_actor_behavior;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

    }

}
