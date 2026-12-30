#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/kewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "engine/entity.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/kewne_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

static inline void wake_hovering_monster(ActorRecord *actor, SpriteFrameState *sprite, ActorRecord *actor_state) {
    SELECT_VIEW_FRAMES(sprite, kewne_wake_direction_frames, actor_state->creature.facing);
    actor_state->creature.state_flags |= ACTOR_HOVERING;
    if (sprite->flags & SPRITE_OFFSCREEN) {
        actor->action_callback.handler = update_kewne_turn;
        return;
    }
    actor->action_phase++;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
}

/* Keeps the monster asleep, passing its turns with a 1 in 8 chance to wake near the player, then sets it hovering
 * again and resumes its actions. */
void update_sleeping_hovering_monster(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                      ActorRecord *actor) {
    s32 actor_flags;
    u16 height_offset;
    u16 bob_offset;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kewne_sleep_direction_frames, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            wake_hovering_monster(body, sprite, actor);
            return;
        }
        dungeon_status = &g_dungeon_status;
        if (dungeon_status->flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                return;
            }
        }
        if (actor->creature.mp == 0) {
            if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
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
            height_offset = body->height_offset.parts.high;
            bob_offset = body->action_work.parts.high;
            body->action_work.parts.high = 0;
            body->action_count = 0;
            body->height_offset.parts.high = height_offset - bob_offset;
            update_carried_monster(body, position, sprite, actor);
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
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 room_index = sprite->room_index;

            if (((room_index == origin->room_index) && (room_index >= 0)) ||
                (get_tile_chebyshev_distance(origin, sprite) < WAKE_RANGE_TILES)) {
                if (!(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                    end_actor_status_effects(actor, STATUS_SLEEP);
                }
            }
        }
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            return;
        }
        wake_hovering_monster(body, sprite, actor);
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        body->action_callback.handler = update_kewne_turn;
        return;
    }
}
