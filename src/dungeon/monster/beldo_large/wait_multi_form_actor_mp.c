#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/beldo_large.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/beldo_large_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Keep large Beldo down while its MP is zero, still handling pushes, lifts and turns, then return to multi-form
 * control. */
void wait_beldo_large_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    SpriteFrameState *sprite_alias;   /* UNRESOLVED C shape (pin): removing it changes the whole function shape; the source shape that makes it unnecessary has not been found */

    u8 *expected_table;
    u8 *current_table;
    s32 pose;
    s32 actor_flags;
    s32 direction_index;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        pose = body->tail.scratch.beldo_large.pose;
        if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
            sprite->frameTable = beldo_large_sleep_direction_frames;
            direction_index =
                (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                DIRECTION_SHIFT;
            select_sprite_entry(sprite, beldo_large_sleep_direction_frames[direction_index & DIRECTION_MASK], 0);
        }
        body->action_phase++;
        return;
    case ACTOR_REST_WAIT:
        pose = body->tail.scratch.beldo_large.pose;
        if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
            current_table = sprite->frameTable;
            expected_table = beldo_large_sleep_direction_frames;
            if (current_table != expected_table) {
                sprite->frameTable = expected_table;
                direction_index =
                    (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
                select_sprite_entry(sprite, expected_table[direction_index & DIRECTION_MASK], 0);
            }
        }
        sprite_alias = sprite;
        if (actor->creature.mp != 0) {
            pose = body->tail.scratch.beldo_large.pose;
            if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
                SELECT_VIEW_FRAMES(sprite_alias, beldo_large_wake_direction_frames, actor->creature.facing);
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite_alias, NULL) != 0) {
                return;
            }
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite_alias, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite_alias, actor);
            update_carried_beldo_large(body, position, sprite_alias, actor);
            return;
        }
        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }
        pose = body->tail.scratch.beldo_large.pose;
        if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
            SELECT_VIEW_FRAMES(sprite_alias, beldo_large_wake_direction_frames, actor->creature.facing);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;
    case ACTOR_REST_END:
        sprite_alias = sprite;
        if (sprite_alias->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_callback.handler = update_beldo_large_turn;
        }
        return;
    }
}
