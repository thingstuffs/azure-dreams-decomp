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

s16 get_tile_chebyshev_distance(void *, void *);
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

/* Advance the actor's action state, directional animation, and completion callback. */
void wait_ghosh_status_and_animate(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity)
{
    SpriteFrameState *reference_pos;
    DungeonGlobalStatus *counter_base;
    DungeonGlobalStatus *reference_base;
    ActorRecord *action_actor;
    s32 entity_flags;
    s32 action_flag;
    s8 room_id;
    u8 *dir_table;
    u8 *dir_table_2;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        dir_table = ghosh_frame_set_12;
        sprite->frameTable = dir_table;
        select_sprite_entry(
            sprite,
            dir_table[VIEW_DIRECTION(entity->facing)],
            0);
        counter_base = &g_dungeon_status;
        counter_base->activity_counts.parts.pending_action_count--;
        actor->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if ((u8)actor->tail.scratch.ghosh.progress.value == 0 && !(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                if (entity->hp_delta != 0) {
                    if (begin_ready_actor_directional_action(actor, position, sprite, ghosh_ready_action_frames) != 0) {
                        return;
                    }
                }
            } else if (entity->hp_delta != 0) {
                reference_base = &g_dungeon_status;
                if (reference_base->pending_display_owner ==
                    NODE_HEADER(entity)) {
                    (*(s32 *)&reference_base->pending_display_owner) &= ~DISPLAY_OWNER_BUSY;
                }
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                return;
            }
            entity_flags = entity->flags1C;
            action_flag = entity_flags & ACTOR_PUSH_PENDING;
            action_actor = actor;
            if (action_flag) {
                begin_pushed_actor_move(action_actor, position, sprite, entity);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(action_actor, position, sprite, entity);
                finish_actor_parent_motion(actor, position, sprite, entity);
                return;
            }
            if (entity->pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                if (check_entity_relation(
                         entity,
                         NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(entity);
            on_actor_status_updated(entity);
            if ((s16)get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
                reference_pos = &reference_tile_object;
                room_id = sprite->room_index;
                if (((room_id == reference_pos->room_index && room_id >= 0) ||
                     get_tile_chebyshev_distance(reference_pos, sprite) < 2) &&
                    (generate_random_value() & 7) == 0) {
                    clear_slots_of_type(entity, STATUS_SLEEP);
                }
            }
            if ((s16)get_entity_effect_value(entity, STATUS_SLEEP) != 0) {
                return;
            }
        }
        dir_table_2 = ghosh_wake_direction_frames;
        sprite->frameTable = dir_table_2;
        select_sprite_entry(
            sprite,
            dir_table_2[VIEW_DIRECTION(entity->facing)],
            0);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->action_callback.handler = ghosh_action_resume_address;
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
        actor->action_callback.handler = ghosh_action_resume_address;
        break;
    default:
        return;
    }
}
