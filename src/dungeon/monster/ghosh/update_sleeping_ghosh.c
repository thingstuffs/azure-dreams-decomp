#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/game_state.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "engine/entity.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/monster/ghosh_frames.h"
#include "dungeon/actor/state.h"

#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/awareness.h"

/* Run Ghosh's sleep: get a 1 in 8 chance to wake on turns taken near the player, then return to its turn routine. */
void update_sleeping_ghosh(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity)
{
    SpriteFrameState *reference_sprite;
    DungeonGlobalStatus *activity_status;
    DungeonGlobalStatus *dungeon_status;
    ActorRecord *action_actor;
    s32 entity_flags;
    s32 push_pending;
    s8 room_id;
    u8 *dir_table;
    u8 *dir_table_2;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        dir_table = ghosh_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, dir_table, entity->creature.facing);
        activity_status = &g_dungeon_status;
        activity_status->activity_counts.parts.pending_action_count--;
        actor->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) != 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->tail.scratch.ghosh.mode == GHOSH_END_NOT_PENDING &&
                !(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                if (entity->creature.hp_delta != 0) {
                    if (apply_healing_or_begin_recoil(actor, position, sprite, ghosh_hurt_direction_frames) != 0) {
                        return;
                    }
                }
            } else if (entity->creature.hp_delta != 0) {
                dungeon_status = &g_dungeon_status;
                if (dungeon_status->pending_display_owner ==
                    NODE_HEADER(entity)) {
                    dungeon_status->pending_display_owner = DISPLAY_OWNER_DONE(dungeon_status->pending_display_owner);
                }
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                return;
            }
            entity_flags = entity->creature.state_flags;
            push_pending = entity_flags & ACTOR_PUSH_PENDING;
            action_actor = actor;
            if (push_pending) {
                begin_pushed_actor_move(action_actor, position, sprite, entity);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(action_actor, position, sprite, entity);
                finish_actor_parent_motion(actor, position, sprite, entity);
                return;
            }
            if (entity->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                if (move_actor_after_in_turn_order(
                         entity,
                         NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(entity);
            on_actor_status_updated(entity);
            if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) != 0) {
                reference_sprite = &reference_tile_object;
                room_id = sprite->room_index;
                if (((room_id == reference_sprite->room_index && room_id >= 0) ||
                     get_tile_chebyshev_distance(reference_sprite, sprite) < WAKE_RANGE_TILES) &&
                    (generate_random_value() & SLEEP_WAKE_ROLL_MASK) == 0) {
                    end_actor_status_effects(entity, STATUS_SLEEP);
                }
            }
            if (get_entity_effect_value(&entity->creature, STATUS_SLEEP) != 0) {
                return;
            }
        }
        dir_table_2 = ghosh_wake_direction_frames;
        SELECT_VIEW_FRAMES(sprite, dir_table_2, entity->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->action_callback.handler = update_main_actor_action_and_facing;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->action_phase++;
        return;
    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->action_callback.handler = update_main_actor_action_and_facing;
        break;
    default:
        return;
    }
}
