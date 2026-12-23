#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
/* Advances Death's action state and directional animation while processing status flags. */
#include "dungeon/monster/death/actor_status_flags_g00165.h"
#include "dungeon/monster/death.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/state.h"

/* Advance the actor action state, handle status flags, and update directional animation. */
void wait_death_status_and_animate(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *world_state;
    u8 *direction_anims_2;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        direction_anims_2 = death_frame_set_2;
        sprite->frameTable = direction_anims_2;
        select_sprite_entry(sprite,
            direction_anims_2[VIEW_DIRECTION(actor->facing)],
            0);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    case ACTOR_REST_WAIT:
    {
        u32 actor_flags;

        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            u8 *direction_anims;

            world_state = &g_dungeon_status;
            if (world_state->flags & TURN_ACTORS_MOVE) {
                return;
            }

            if (actor->hp_delta != 0) {
                if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
                    return;
                }
            }

            if (actor->mp == 0) {
                if (world_state->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            actor_flags = actor->flags1C;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (actor_flags & ACTOR_LIFTED) {
                u16 current_amount;
                u16 pending_amount;
                u32 packed_adjustment;

                begin_actor_move_to_target_facing(body, position, sprite, actor);
                current_amount = body->height_offset.parts.high;
                pending_amount = body->action_data.halves.high;
                packed_adjustment = body->action_data.height;
                body->action_data.halves.high = 0;
                body->tail.scratch.death.unk_B8 = 0;
                body->tail.scratch.death.velocity = 0;
                body->tail.scratch.death.acceleration = 0;
                body->height_offset.parts.high = current_amount - pending_amount;
                body->tail.scratch.death.saved_motion = packed_adjustment;
                func_801743F0(body, position, sprite, actor);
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
            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                SpriteFrameState *reference_pos;
                s8 room_id;

                reference_pos = &reference_tile_object;
                room_id = sprite->room_index;
                if ((((room_id == reference_pos->room_index) &&
                      (room_id >= 0)) ||
                     (get_tile_chebyshev_distance(reference_pos, sprite) < 2)) &&
                    !(generate_random_value() & 7)) {
                    clear_slots_of_type(actor, STATUS_SLEEP);
                }
            }

            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }

            direction_anims = death_frame_set_3;
            sprite->frameTable = direction_anims;
            select_sprite_entry(sprite,
                direction_anims[VIEW_DIRECTION(actor->facing)],
                0);
            actor->flags1C |= ACTOR_HOVERING;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = death_action_resume_address;
                return;
            }

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            u8 *direction_anims;

            direction_anims = death_frame_set_3;
            (sprite ->frameTable) = direction_anims;
            select_sprite_entry(sprite,
                direction_anims[VIEW_DIRECTION(actor->facing)],
                0);
            actor->flags1C |= ACTOR_HOVERING;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = death_action_resume_address;
                return;
            }

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }
    }
    case ACTOR_REST_END:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        } else {
            return;
        }
        body->action_callback.handler = death_action_resume_address;
        return;
    }
}

/* Advance actor states and directional animations while handling entity flags. */
void wait_death_mp_and_animate(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity) {
    u32 entity_flags;

    switch (actor->action_phase) {
    case ACTOR_REST_BEGIN:
    {
        DungeonGlobalStatus *dungeon_state;
        u8 *direction_frames;

        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        dungeon_state = &g_dungeon_status;
        dungeon_state->activity_counts.parts.pending_action_count--;
        direction_frames = death_frame_set_2;
        animation->frameTable = direction_frames;
        select_sprite_entry(animation,
            direction_frames[VIEW_DIRECTION(entity->facing)],
            0);
        actor->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (entity->mp != 0) {
            DungeonGlobalStatus *status_page;

            animation->frameTable = death_frame_set_3;
            select_sprite_entry(animation,
                death_frame_set_3[VIEW_DIRECTION(entity->facing)],
                0);
            entity->flags1C |= ACTOR_HOVERING;
            status_page = &g_dungeon_status;
            status_page->activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, animation, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        entity_flags = entity->flags1C;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, animation, entity);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            u16 actor_value;
            u16 value_delta;
            u32 packed_delta;

            begin_actor_move_to_target_facing(actor, position, animation, entity);
            actor_value = actor->height_offset.parts.high;
            value_delta = actor->action_data.halves.high;
            packed_delta = actor->action_data.height;
            actor->action_data.halves.high = 0;
            actor->tail.scratch.death.unk_B8 = 0;
            actor->tail.scratch.death.velocity = 0;
            actor->tail.scratch.death.acceleration = 0;
            actor->height_offset.parts.high = actor_value - value_delta;
            actor->tail.scratch.death.saved_motion = packed_delta;
            func_801743F0(actor, position, animation, entity);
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
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->mp == 0) {
            return;
        }

        animation->frameTable = death_frame_set_3;
        select_sprite_entry(animation,
            death_frame_set_3[VIEW_DIRECTION(entity->facing)],
            0);
        entity->flags1C |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->action_phase++;
        return;
    case ACTOR_REST_END:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *dungeon_state;

            dungeon_state = &g_dungeon_status;
            dungeon_state->activity_counts.parts.pending_action_count--;
            actor->action_callback.handler = death_action_resume_address;
        }

        return;
    default:
        return;
    }
}
