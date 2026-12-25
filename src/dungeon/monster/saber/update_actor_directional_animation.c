#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"

#include "dungeon/monster/saber.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"



/* Updates actor state, directional animation, and the shared transition counter. */
void update_actor_directional_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *shared_state;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = saber_direction_frames_2;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, saber_direction_frames_2[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (entity->mp != 0) {
            DungeonGlobalStatus *shared_counter;

            sprite->frameTable = saber_action_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, saber_action_direction_frames[direction & DIRECTION_MASK], 0);
            shared_counter = &g_dungeon_status;
            shared_counter->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            shared_state = &g_dungeon_status;
            if (shared_state->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (entity->hp_delta != 0) {
                if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                    return;
                }
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                return;
            }
            entity_flags = entity->flags1C;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, entity);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, sprite, entity);
                update_carried_monster(body, position, sprite, entity);
                return;
            }
            if (entity->pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(entity) != 0) {
                if (check_entity_relation(entity,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
                update_actor_status_and_mp(entity);
            } else {
                update_actor_status_and_mp(entity);
            }
            on_actor_status_updated(entity);
            if (entity->mp == 0) {
                return;
            }
            sprite->frameTable = saber_action_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, saber_action_direction_frames[direction & DIRECTION_MASK], 0);
            shared_state->activity_counts.parts.pending_action_count++;
        }
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = saber_behavior_entry;

        return;
    default:
        return;
    }
}
