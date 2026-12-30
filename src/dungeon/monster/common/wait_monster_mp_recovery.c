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

/* Keeps Saber down while its MP is zero, handling pushes, lifts and turns, then gets it up and returns to its
 * behavior. */
void wait_monster_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *dungeon_status;
    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = saber_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, saber_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *activity_status;

            sprite->frameTable = saber_action_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, saber_action_direction_frames[direction & DIRECTION_MASK], 0);
            activity_status = &g_dungeon_status;
            activity_status->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                    return;
                }
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            entity_flags = actor->creature.state_flags;
            if (entity_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (entity_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_monster(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
                update_actor_status_and_mp(actor);
            } else {
                update_actor_status_and_mp(actor);
            }
            on_actor_status_updated(actor);
            if (actor->creature.mp == 0) {
                return;
            }
            sprite->frameTable = saber_action_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, saber_action_direction_frames[direction & DIRECTION_MASK], 0);
            dungeon_status->activity_counts.parts.pending_action_count++;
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
