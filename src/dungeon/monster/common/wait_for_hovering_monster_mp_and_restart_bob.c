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





/* Keeps Kid down while its MP is zero, handling damage, pushes, lifts and turns, then lets it hover, clears the
 * MP-empty flag and resumes. */
void wait_for_hovering_monster_mp_and_restart_bob(ActorRecord *action, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    ObjectPosition *saved_position;
    DungeonGlobalStatus *dungeon_state;
    s32 direction;

    saved_position = position;

    switch (action->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        sprite->frameTable = kid_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, kid_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        action->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (entity->creature.mp != 0) {
            DungeonGlobalStatus *counter_state;

            sprite->frameTable = kid_reset_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            select_sprite_entry(sprite, kid_reset_direction_frames[direction & DIRECTION_MASK], 0);
            entity->creature.state_flags |= ACTOR_HOVERING;
            counter_state = &g_dungeon_status;
            counter_state->activity_counts.parts.pending_action_count++;
            action->action_phase++;
            return;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if ((entity->creature.hp_delta != 0) &&
            apply_healing_or_begin_recoil(action, saved_position, sprite, 0)) {
            return;
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(action, saved_position, sprite, entity);
            return;
        }

        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(action, saved_position, sprite, entity);
            action->tail.scratch.kid.bob_frame = 0;
            update_carried_monster(action, saved_position, sprite, entity);
            return;
        }

        if (entity->creature.pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            ActorRecord *previous_actor;
            ActorRecord *owner = primary_actor_record;

            previous_actor = NODE_BODY(owner->creature.previous_actor_header);
            if (move_actor_after_in_turn_order(entity,
                    previous_actor) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->creature.mp == 0) {
            return;
        }

        sprite->frameTable = kid_reset_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, kid_reset_direction_frames[direction & DIRECTION_MASK], 0);
        entity->creature.state_flags |= ACTOR_HOVERING;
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
        entity->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
        action->action_callback.handler = update_kid_behavior;
        return;
    }

    default:
        return;
    }
}
