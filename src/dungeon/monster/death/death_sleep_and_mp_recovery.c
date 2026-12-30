#include "engine/entity/effect_slots.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
/* Advances Death's action state and directional animation while processing status flags. */
#include "dungeon/monster/death/death_sleep_and_mp_recovery.h"
#include "dungeon/monster/death.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/monster/kewne.h"

/* Show Death asleep and update its status and MP on its turns. When sleep ends, select the wake animation, restore
 * hovering and return to action selection. */
void update_sleeping_death(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    u8 *direction_anims_2;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        direction_anims_2 = death_sleep_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_anims_2, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    case ACTOR_REST_WAIT:
    {
        u32 actor_flags;

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            u8 *direction_anims;

            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
                return;
            }

            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, 0) != 0) {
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
                u16 height_offset;
                u16 action_height;
                u32 saved_action_height;

                begin_carried_actor_state(body, position, sprite, actor);
                height_offset = body->height_offset.parts.high;
                action_height = body->action_data.halves.high;
                saved_action_height = body->action_data.height;
                body->action_data.halves.high = 0;
                body->tail.scratch.death.unk_B8 = 0;
                body->tail.scratch.death.velocity = 0;
                body->tail.scratch.death.acceleration = 0;
                body->height_offset.parts.high = height_offset - action_height;
                body->tail.scratch.death.saved_motion = saved_action_height;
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
                SpriteFrameState *reference_sprite;
                s8 room_id;

                reference_sprite = &reference_tile_object;
                room_id = sprite->room_index;
                if ((((room_id == reference_sprite->room_index) &&
                      (room_id >= 0)) ||
                     (get_tile_chebyshev_distance(reference_sprite, sprite) < WAKE_RANGE_TILES)) &&
                    !(generate_random_value() & SLEEP_WAKE_ROLL_MASK)) {
                    end_actor_status_effects(actor, STATUS_SLEEP);
                }
            }

            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }

            direction_anims = death_wake_direction_frames;
            SELECT_VIEW_FRAMES(sprite, direction_anims, actor->creature.facing);
            actor->creature.state_flags |= ACTOR_HOVERING;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = dispatch_death_actions;
                return;
            }

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        } else {
            u8 *direction_anims;

            direction_anims = death_wake_direction_frames;
            (sprite ->frameTable) = direction_anims;
            select_sprite_entry(sprite,
                direction_anims[VIEW_DIRECTION(actor->creature.facing)],
                0);
            actor->creature.state_flags |= ACTOR_HOVERING;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                body->action_callback.handler = dispatch_death_actions;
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
        body->action_callback.handler = dispatch_death_actions;
        return;
    }
}

/* Keep Death down while its MP is zero, handling damage, pushes, lifts and turns, then let it hover again and return
 * to its actions. */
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
        direction_frames = death_sleep_direction_frames;
        SELECT_VIEW_FRAMES(animation, direction_frames, entity->creature.facing);
        actor->action_phase++;
        return;
    }
    case ACTOR_REST_WAIT:
        if (entity->creature.mp != 0) {
            DungeonGlobalStatus *status_page;

            SELECT_VIEW_FRAMES(animation, death_wake_direction_frames, entity->creature.facing);
            entity->creature.state_flags |= ACTOR_HOVERING;
            status_page = &g_dungeon_status;
            status_page->activity_counts.parts.pending_action_count++;
            actor->action_phase++;
            return;
        }

        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, position, animation, 0) != 0) {
                return;
            }
        }

        if (has_pending_actor_or_turn_action(entity) != 0) {
            return;
        }

        entity_flags = entity->creature.state_flags;
        if (entity_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, animation, entity);
            return;
        }

        if (entity_flags & ACTOR_LIFTED) {
            u16 height_offset;
            u16 action_height;
            u32 saved_action_height;

            begin_carried_actor_state(actor, position, animation, entity);
            height_offset = actor->height_offset.parts.high;
            action_height = actor->action_data.halves.high;
            saved_action_height = actor->action_data.height;
            actor->action_data.halves.high = 0;
            actor->tail.scratch.death.unk_B8 = 0;
            actor->tail.scratch.death.velocity = 0;
            actor->tail.scratch.death.acceleration = 0;
            actor->height_offset.parts.high = height_offset - action_height;
            actor->tail.scratch.death.saved_motion = saved_action_height;
            update_carried_monster(actor, position, animation, entity);
            return;
        }

        if (entity->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(entity) != 0) {
            if (move_actor_after_in_turn_order(entity,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(entity);
        on_actor_status_updated(entity);
        if (entity->creature.mp == 0) {
            return;
        }

        SELECT_VIEW_FRAMES(animation, death_wake_direction_frames, entity->creature.facing);
        entity->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        actor->action_phase++;
        return;
    case ACTOR_REST_END:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            DungeonGlobalStatus *dungeon_state;

            dungeon_state = &g_dungeon_status;
            dungeon_state->activity_counts.parts.pending_action_count--;
            actor->action_callback.handler = dispatch_death_actions;
        }

        return;
    default:
        return;
    }
}
