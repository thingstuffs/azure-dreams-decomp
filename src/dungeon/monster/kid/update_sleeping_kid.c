#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/kid.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kid_frames.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Animates Kid falling asleep and waking and takes its sleeping turns, in which it may wake if the player is near,
 * then hands back to its behavior. */
void update_sleeping_kid(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        body->height_offset.v += WORLD_UNITS(16);
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kid_sleep_direction_frames, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, kid_wake_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = update_kid_turn;
                return;
            }
            body->action_timer = 3;
            body->action_state_flags &= 0xBFFF;

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                    return;
                }
            }
            if (actor->creature.mp == 0) {
                if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(body, position, sprite, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                body->tail.scratch.kid.bob_frame = 0;
                update_carried_monster(body, position, sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                void *current_body;
                ActorRecord *current_actor;
                ActorRecord *primary_actor = primary_actor_record;

                current_body = actor;
                current_actor = current_body;
                if (move_actor_after_in_turn_order(current_actor,
                                                   NODE_BODY(primary_actor->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *player_sprite = &reference_tile_object;
                s8 room_index = sprite->room_index;

                if (((room_index == player_sprite->room_index) && (room_index >= 0)) ||
                    (get_tile_chebyshev_distance(player_sprite, sprite) < WAKE_RANGE_TILES)) {
                    if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, kid_wake_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                actor->creature.state_flags &= ~ACTOR_ASLEEP;
                body->action_callback.handler = update_kid_turn;
                return;
            }
            body->action_timer = 3;
            body->action_state_flags &= 0xBFFF;

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

    case ACTOR_REST_END:
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_state_flags |= 0x4000; /* set and cleared, nothing reads it */
            position->velocity_z.v = WORLD_UNITS(-20);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_z.v = 0;
        body->tail.scratch.kid.bob_frame = 0;
        SELECT_VIEW_FRAMES(sprite, kid_direction_frames, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;

        body->action_callback.handler = update_kid_turn;

        return;
    }
}
