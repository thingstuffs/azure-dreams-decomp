#include "dungeon/monster/kewne.h"
#include "shared/sprite_source.h"
#include "dungeon/effect/motion.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "engine/node.h"
#include "sdk/libgte.h"
#include "dungeon.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/actor/callback.h"

#include "shared/record_ptrs.h"
#include "dungeon/monster/mandara.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/modules.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"
#include "dungeon/monster/mandara_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/monster/dragon/transition_effect.h"

enum {
    MANDARA_DODGE_FACE_ATTACK = 0,
    MANDARA_DODGE_WAIT_FOR_ARRIVAL = 1,
    MANDARA_DODGE_MOVE_AND_EMIT = 2,
    MANDARA_DODGE_HOLD = 3,
    MANDARA_DODGE_RETURN = 4
};

/* Selects movement, attacks, and spells from actor status, including a timed directional particle
 * sequence. */
void update_mandara_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u32 state_flags;
    u16 facing_flags;
    s8 room_index;
    u32 spin_choice_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_stored_entity_path(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != mandara_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, mandara_sleep_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == mandara_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = MANDARA_SLEEP_CHANGE_COLOURS;
            body->action_callback.handler = NULL;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, mandara_sleep_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != mandara_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, actor->creature.facing);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        if (actor->creature.property_flags & ACTOR_ATTACK_DODGED) {
            switch (body->tail.scratch.mandara.phase) {
            case MANDARA_DODGE_FACE_ATTACK:
                if (sprite->frameTable != mandara_dodge_direction_frames) {
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                    body->tail.scratch.mandara.saved_facing = actor->creature.facing;
                    actor->creature.facing =
                        (actor->creature.movement_facing + ANGLE_HALF_TURN) & ANGLE_MASK;
                    sprite->flags &= ~SPRITE_ANIM_DONE;
                    body->action_data.halves.high = 300;
                }
                body->tail.scratch.mandara.phase++;
                return;

            case MANDARA_DODGE_WAIT_FOR_ARRIVAL: {
                u16 timer = --body->action_data.halves.high;
                if ((s16)timer <= 0 ||
                    actor->creature.hp_delta != 0) {
                    g_dungeon_status.activity_counts.parts.pending_action_count--;
                    position->velocity_x.v = position->velocity_y.v = 0;
                    set_record_integer_tile_center(position,
                                                   sprite->tile_x, sprite->tile_y);
                    actor->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
                    body->tail.scratch.mandara.phase = MANDARA_DODGE_FACE_ATTACK;
                    return;
                }
                if (actor->creature.property_flags & ACTOR_ATTACK_ARRIVED) {
                    body->tail.scratch.mandara.phase++;
                    SELECT_VIEW_FRAMES(sprite, mandara_dodge_direction_frames, actor->creature.facing);
                    body->action_data.halves.high = 0;
                    return;
                }
                return;
            }

            case MANDARA_DODGE_MOVE_AND_EMIT: {
                s16 old_timer;
                s32 dodge_scale;
                ObjectNodeHeader *particle_node;
                MandaraParticleBody *particle;
                SpriteFrameState *particle_sprite;

                position->velocity_x.v =
                    dir_step_x[actor->creature.movement_facing >> DIRECTION_SHIFT] << 16;
                position->velocity_y.v =
                    dir_step_y[actor->creature.movement_facing >> DIRECTION_SHIFT] << 16;
                dodge_scale = rsin(body->action_data.halves.high << 8);
                position->velocity_x.v += position->velocity_x.v * dodge_scale >> 9;
                dodge_scale = rsin(body->action_data.halves.high << 8);
                position->velocity_y.v += position->velocity_y.v * dodge_scale >> 9;

                particle_node = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle_node != NULL) {
                    register_node(particle_node, project_sprite_chain);
                    particle_node->update_callback = retire_finished_sprite_effect;
                    particle_sprite = particle_node->sprite;
                    particle_node->position->x.v = position->x.v;
                    particle_node->position->y.v = position->y.v;
                    particle_node->position->z.v = position->z.v;
                    particle_sprite->scale_x = particle_sprite->scale_y = ONE;
                    particle_sprite->tpage_abr = 0;
                    particle_sprite->frame_entry = &secondary_sprite;
                    particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_sprite->source = secondary_sprite.source;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = COLOR_NEUTRAL;
                    particle = NODE_BODY(particle_node);
                    particle->unread_byte = 0;
                }

                old_timer = body->action_data.halves.high++;
                if (old_timer >= 3) {
                    sprite->flags &= ~SPRITE_ANIM_PAUSED;
                    position->velocity_x.v = position->velocity_y.v = 0;
                    body->action_data.halves.high = 4;
                    body->tail.scratch.mandara.phase++;
                    return;
                }
                return;
            }

            case MANDARA_DODGE_HOLD: {
                u16 timer = --body->action_data.halves.high;
                if ((s16)timer <= 0) {
                    sprite->flags &= ~SPRITE_ANIM_PAUSED;
                    position->velocity_x.v = position->velocity_y.v = 0;
                    body->action_data.halves.high = 3;
                    body->tail.scratch.mandara.phase++;
                    return;
                }
                return;
            }

            case MANDARA_DODGE_RETURN:
                position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 15) >> 1;
                position->velocity_y.v = (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 15) >> 1;
                body->action_data.halves.high--;
                if (body->action_data.halves.high <= 0) {
                    g_dungeon_status.activity_counts.parts.pending_action_count--;
                    position->velocity_x.v = position->velocity_y.v = 0;
                    set_record_integer_tile_center(position,
                                                   sprite->tile_x, sprite->tile_y);
                    actor->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
                    actor->creature.facing = body->tail.scratch.mandara.saved_facing;
                    SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, actor->creature.facing);
                    body->tail.scratch.mandara.phase = MANDARA_DODGE_FACE_ATTACK;
                    return;
                }
                return;
            default:
                return;
            }
        } else {
            body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
            if (actor->creature.hp_delta == 0 ||
                apply_healing_or_begin_recoil(body, position, sprite, mandara_hurt_direction_frames) == 0) {
                if (actor->creature.state_flags & ACTOR_LIFTED) {
                    begin_carried_actor_state(body, position, sprite, actor);
                    update_carried_monster(body, position, sprite, actor);
                    return;
                }
                if (can_entity_gain_level(actor) != 0) {
                    apply_pending_actor_level_up(body, position, sprite, actor);
                }
            } else {
                return;
            }
        }
    }

    room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_index;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_monster_move(body, position, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
                (move_actor_after_in_turn_order(
                     actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0)) {
                return;
            }
            if (resolve_monster_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                choose_monster_move(body, position, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if ((actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) == TURN_ACTION_SPECIAL) {
                spin_choice_flags = body->action_state_flags | MANDARA_SPIN_CHOSEN;
            } else {
                spin_choice_flags = body->action_state_flags & ~MANDARA_SPIN_CHOSEN;
            }
            body->action_state_flags = spin_choice_flags;
            if (try_mandara_attack(body, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_mandara_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3: {
            s16 facing;

            facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y,
                &facing_flags);
            actor->creature.facing = facing;
            if (primary_actor_record->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, mandara_spell_direction_frames, update_mandara_turn);
                return;
            }
        }
        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, mandara_spell_direction_frames, update_mandara_turn);
            return;

        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_monster_move(body, position, sprite, actor);
            return;
        }
    }

    state_flags =
        actor->creature.state_flags;
    if (!(state_flags & ACTOR_PLAYER_SIDE)) {
        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            u32 facing_blockers =
                state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED);
            if (!facing_blockers) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &facing_flags);
                }
            }
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
        !(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
        if (sprite->frameTable != mandara_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, actor->creature.facing);
        }
    }
}
