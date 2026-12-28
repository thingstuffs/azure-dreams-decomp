#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
/* Updates Garuda's animation and dispatches callbacks for active status effects. */
#include "dungeon/monster/garuda/actor_status_events_g00019.h"
#include "dungeon/monster/garuda.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/state.h"

/* Keeps Garuda asleep on the ground, handling damage, pushes, lifts and turns; once it wakes, it hovers again and
 * returns to its actions. */
void update_sleeping_garuda(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    void *context = position;
    s32 status_flags;
    u16 current_value;
    u16 value_adjustment;
    u32 updated_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, garuda_sleep_direction_frames, actor->creature.facing);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            SELECT_VIEW_FRAMES(sprite, garuda_wake_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {

                g_dungeon_status.activity_counts.parts.pending_action_count++;
                body->action_phase++;
                return;
            }
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            body->action_callback.handler = dispatch_garuda_actions;
            return;
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, context, sprite, 0) != 0) {
                return;
            }
        }
        if (actor->creature.mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(body, context, sprite, actor);
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        status_flags = actor->creature.state_flags;
        if (status_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, context, sprite, actor);
            return;
        }
        if (status_flags & ACTOR_LIFTED) {

            begin_carried_actor_state(body, context, sprite, actor);
            current_value = body->height_offset.parts.high;
            value_adjustment = body->action_data.halves.high;
            body->action_data.halves.high = 0;
            body->tail.scratch.garuda.bob_phase = 0;
            body->height_offset.parts.high = current_value - value_adjustment;
            func_80173834(body, context, sprite, actor);
            return;
        }
        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            ActorRecord *owner = primary_actor_record;

            if (move_actor_after_in_turn_order(actor,
                    NODE_BODY(owner->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 tile = sprite->room_index;

            if (((tile == origin->room_index) && (tile >= 0)) ||
                (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                if (!(generate_random_value() & 7)) {
                    end_actor_status_effects(actor, STATUS_SLEEP);
                }
            }
        }
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, garuda_wake_direction_frames, actor->creature.facing);

        updated_flags = actor->creature.state_flags;
        updated_flags |= ACTOR_HOVERING;
        actor->creature.state_flags = updated_flags;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            body->action_callback.handler = dispatch_garuda_actions;
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;

        body->action_callback.handler = dispatch_garuda_actions;

        return;

    default:
        return;
    }
}

/* Keep Garuda down while its MP is zero, handling damage, pushes, lifts and turns, then let it hover and clear its
 * MP-empty and sleep flags. */
void wait_garuda_mp_and_animate(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 actor_flags;

    switch (entity->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        u8 *direction_table;

        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        direction_table = garuda_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        entity->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {

            SELECT_VIEW_FRAMES(sprite, garuda_wake_direction_frames, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            entity->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(entity, position, sprite, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, sprite, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            u16 previous_total;
            u16 pending_decrease;

            begin_carried_actor_state(entity, position, sprite, actor);
            previous_total = entity->height_offset.parts.high;
            pending_decrease = entity->action_data.halves.high;
            entity->action_data.halves.high = 0;
            entity->tail.scratch.garuda.bob_phase = 0;
            entity->height_offset.parts.high = previous_total - pending_decrease;
            func_80173834(entity, position, sprite, actor);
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

        SELECT_VIEW_FRAMES(sprite, garuda_wake_direction_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;

        entity->action_phase++;
        return;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            entity->action_callback.handler = dispatch_garuda_actions;
        }

        return;
    }
}
