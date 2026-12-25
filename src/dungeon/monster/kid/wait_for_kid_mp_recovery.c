#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/kid_frames.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"





/* Advances entity animation states and handles pending actions. */
void wait_for_hovering_monster_mp_and_restart_bob(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectPosition *saved_context;
    DungeonGlobalStatus *dungeon_state;
    s32 direction;

    saved_context = context;
#define action action
#define context saved_context
#define sprite sprite

    switch (action->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        sprite->frameTable = kid_alt_spawn_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, kid_alt_spawn_direction_frames[direction & DIRECTION_MASK], 0);
        action->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (entity->mp != 0) {
            DungeonGlobalStatus *counter_state;

            sprite->frameTable = kid_frame_set_3;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, kid_frame_set_3[direction & DIRECTION_MASK], 0);
            entity->flags1C |= ACTOR_HOVERING;
            counter_state = &g_dungeon_status;
            counter_state->activity_counts.parts.pending_action_count++;
            action->action_phase++;
            return;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if ((entity->hp_delta != 0) &&
            begin_ready_actor_directional_action(action, context, sprite, 0)) {
            return;
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        if (entity->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(action, context, sprite, entity);
            return;
        }

        if (entity->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(action, context, sprite, entity);
            action->tail.scratch.kid.bob_frame = 0;
            func_80174218(action, context, sprite, entity);
            return;
        }

        if (entity->pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            ActorRecord *previous_actor;
            ActorRecord *owner = primary_actor_record;

            previous_actor = NODE_BODY(owner->previous_actor_header);
            if (check_entity_relation(entity,
                    previous_actor) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->mp == 0) {
            return;
        }

        sprite->frameTable = kid_frame_set_3;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, kid_frame_set_3[direction & DIRECTION_MASK], 0);
        entity->flags1C |= ACTOR_HOVERING;
        dungeon_state->activity_counts.parts.pending_action_count++;

        action->action_phase++;
        return;

    case ACTOR_REST_END:
    {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        entity->flags1C &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
        action->action_callback.handler = update_kid_behavior;
        return;
    }

    default:
        return;
    }
}
