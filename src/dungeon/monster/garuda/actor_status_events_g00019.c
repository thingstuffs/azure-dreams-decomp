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

/* Updates actor state, animation, and callback according to entity status flags. */
void wait_garuda_status_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
        sprite->frameTable = garuda_frame_set_2;
        select_sprite_entry(sprite,
            garuda_frame_set_2[VIEW_DIRECTION(actor->facing)],
            0);

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) == 0) {
            sprite->frameTable = garuda_frame_set_1;
            select_sprite_entry(sprite,
                garuda_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
            actor->flags1C |= ACTOR_HOVERING;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {

                g_dungeon_status.activity_counts.parts.pending_action_count++;
                body->action_phase++;
                return;
            }
            actor->flags1C &= ~ACTOR_ASLEEP;
            body->action_callback.address = garuda_action_resume_address;
            return;
        }
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, context, sprite, 0) != 0) {
                return;
            }
        }
        if (actor->mp == 0) {
            if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            advance_actor_pending_action(body, context, sprite, actor);
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        status_flags = actor->flags1C;
        if (status_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, context, sprite, actor);
            return;
        }
        if (status_flags & ACTOR_LIFTED) {

            begin_actor_move_to_target_facing(body, context, sprite, actor);
            current_value = body->height_offset.parts.high;
            value_adjustment = body->action_data.halves.high;
            body->action_data.halves.high = 0;
            body->tail.scratch.garuda.bob_phase = 0;
            body->height_offset.parts.high = current_value - value_adjustment;
            func_80173834(body, context, sprite, actor);
            return;
        }
        if (actor->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            ActorRecord *owner = primary_actor_record;

            if (check_entity_relation(actor,
                    NODE_BODY(owner->previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin = &reference_tile_object;
            s8 tile = sprite->room_index;

            if (((tile == origin->room_index) && (tile >= 0)) ||
                (get_tile_chebyshev_distance(origin, sprite) < 2)) {
                if (!(generate_random_value() & 7)) {
                    clear_slots_of_type(actor, STATUS_SLEEP);
                }
            }
        }
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            return;
        }
        sprite->frameTable = garuda_frame_set_1;
        select_sprite_entry(sprite,
            garuda_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);

        updated_flags = actor->flags1C;
        updated_flags |= ACTOR_HOVERING;
        actor->flags1C = updated_flags;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            actor->flags1C &= ~ACTOR_ASLEEP;
            body->action_callback.address = garuda_action_resume_address;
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
        actor->flags1C &= ~ACTOR_ASLEEP;

        body->action_callback.address = garuda_action_resume_address;

        return;

    default:
        return;
    }
}

/* Advance the entity state, updating directional sprites and handling actor events. */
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
        direction_table = garuda_frame_set_2;
        sprite->frameTable = direction_table;
        select_sprite_entry(sprite,
            direction_table[VIEW_DIRECTION(actor->facing)],
            0);
        entity->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (actor->mp != 0) {

            sprite->frameTable = garuda_frame_set_1;
            select_sprite_entry(sprite,
                garuda_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
            actor->flags1C |= ACTOR_HOVERING;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            entity->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(entity, position, sprite, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, sprite, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            u16 previous_total;
            u16 pending_decrease;

            begin_actor_move_to_target_facing(entity, position, sprite, actor);
            previous_total = entity->height_offset.parts.high;
            pending_decrease = entity->action_data.halves.high;
            entity->action_data.halves.high = 0;
            entity->tail.scratch.garuda.bob_phase = 0;
            entity->height_offset.parts.high = previous_total - pending_decrease;
            func_80173834(entity, position, sprite, actor);
            return;
        }

        if (actor->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {

            if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->mp == 0) {
            return;
        }

        sprite->frameTable = garuda_frame_set_1;
        select_sprite_entry(sprite,
            garuda_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        actor->flags1C |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;

        entity->action_phase++;
        return;
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {

            g_dungeon_status.activity_counts.parts.pending_action_count--;
            actor->flags1C &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
            entity->action_callback.address = &garuda_action_resume_address;
        }

        return;
    }
}
