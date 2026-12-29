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
void update_mandara_behavior(ActorRecord *self_object, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    u32 state_flags;
    u16 facing_flags;
    s8 room_index;
    u32 spin_choice_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        self_object->action_id = ACTOR_STATE_NO_OP;
        advance_stored_entity_path(self_object, motion, sprite, entity);
        return;
    }

    if (entity->creature.mp == 0) {
        begin_actor_out_of_mp(self_object, motion, sprite, entity);
        if (sprite->frameTable != mandara_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, mandara_sleep_direction_frames, entity->creature.facing);
        }
        return;
    }

    if (entity->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == mandara_sleep_direction_frames) {
            self_object->action_id = ACTOR_STATE_ASLEEP;
            self_object->action_phase = MANDARA_SLEEP_CHANGE_COLOURS;
            self_object->action_callback.handler = 0;
            entity->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(self_object, motion, sprite, mandara_sleep_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {

        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(self_object, motion, sprite, entity);
            return;
        }

        if (self_object->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != mandara_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, entity->creature.facing);
            }
            self_object->action_id = ACTOR_STATE_NO_OP;
        }

        if (entity->creature.property_flags & ACTOR_ATTACK_DODGED) {
            switch (self_object->tail.scratch.mandara.phase) {
            case MANDARA_DODGE_FACE_ATTACK:
                if (sprite->frameTable != mandara_dodge_direction_frames) {
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                    self_object->tail.scratch.mandara.saved_facing = entity->creature.facing;
                    entity->creature.facing =
                        (entity->creature.movement_facing + ANGLE_HALF_TURN) & ANGLE_MASK;
                    sprite->flags &= ~SPRITE_ANIM_DONE;
                    self_object->action_data.halves.high = 300;
                }
                self_object->tail.scratch.mandara.phase++;
                return;

            case MANDARA_DODGE_WAIT_FOR_ARRIVAL:
            {
                u16 timer = --self_object->action_data.halves.high;
                if ((s16)timer <= 0 ||
                    entity->creature.hp_delta != 0) {
                    g_dungeon_status.activity_counts.parts.pending_action_count--;
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                    set_record_integer_tile_center(motion,
                        sprite->tile_x, sprite->tile_y);
                    entity->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
                    self_object->tail.scratch.mandara.phase = MANDARA_DODGE_FACE_ATTACK;
                    return;
                }
                if (entity->creature.property_flags & ACTOR_ATTACK_ARRIVED) {
                    self_object->tail.scratch.mandara.phase++;
                    SELECT_VIEW_FRAMES(sprite, mandara_dodge_direction_frames, entity->creature.facing);
                    self_object->action_data.halves.high = 0;
                    return;
                }
                return;
            }

            case MANDARA_DODGE_MOVE_AND_EMIT:
            {
                s16 old_timer;
                s32 dodge_scale;
                ObjectNodeHeader *particle_node;
                MandaraParticleBody *particle;
                SpriteFrameState *particle_sprite;

                motion->velocity_x.v =
                    dir_step_x[entity->creature.movement_facing >> DIRECTION_SHIFT] << 16;
                motion->velocity_y.v =
                    dir_step_y[entity->creature.movement_facing >> DIRECTION_SHIFT] << 16;
                dodge_scale = rsin(self_object->action_data.halves.high << 8);
                motion->velocity_x.v = motion->velocity_x.v +
                    (motion->velocity_x.v * dodge_scale >> 9);
                dodge_scale = rsin(self_object->action_data.halves.high << 8);
                motion->velocity_y.v = motion->velocity_y.v +
                    (motion->velocity_y.v * dodge_scale >> 9);

                particle_node = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle_node != 0) {
                    register_node(particle_node, project_sprite_chain);
                    particle_node->update_callback = retire_finished_sprite_effect;
                    particle_sprite = particle_node->sprite;
                    particle_node->position->x.v = motion->x.v;
                    particle_node->position->y.v = motion->y.v;
                    particle_node->position->z.v = motion->z.v;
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

                old_timer = self_object->action_data.halves.high++;
                if (old_timer >= 3) {
                    sprite->flags &= ~SPRITE_ANIM_PAUSED;
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                    self_object->action_data.halves.high = 4;
                    self_object->tail.scratch.mandara.phase++;
                    return;
                }
                return;
            }

            case MANDARA_DODGE_HOLD:
            {
                u16 timer = --self_object->action_data.halves.high;
                if ((s16)timer <= 0) {
                    sprite->flags &= ~SPRITE_ANIM_PAUSED;
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                    self_object->action_data.halves.high = 3;
                    self_object->tail.scratch.mandara.phase++;
                    return;
                }
                return;
            }

            case MANDARA_DODGE_RETURN:
            {
                motion->velocity_x.v = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 15) >> 1;
                motion->velocity_y.v = (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 15) >> 1;
                self_object->action_data.halves.high--;
                if (self_object->action_data.halves.high <= 0) {
                    g_dungeon_status.activity_counts.parts.pending_action_count--;
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                    set_record_integer_tile_center(motion,
                        sprite->tile_x, sprite->tile_y);
                    entity->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
                    entity->creature.facing = self_object->tail.scratch.mandara.saved_facing;
                    SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, entity->creature.facing);
                    self_object->tail.scratch.mandara.phase = MANDARA_DODGE_FACE_ATTACK;
                    return;
                }
                return;
            }
            default:
                return;
            }
        } else {
            self_object->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
            if (entity->creature.hp_delta == 0 ||
                apply_healing_or_begin_recoil(self_object, motion, sprite, mandara_hurt_direction_frames) == 0) {
                if (entity->creature.state_flags & ACTOR_LIFTED) {
                    begin_carried_actor_state(self_object, motion, sprite, entity);
                    func_80174250(self_object, motion, sprite, entity);
                    return;
                }
                if (can_entity_gain_level(entity) != 0) {
                    apply_pending_actor_level_up(self_object, motion, sprite, entity);
                }
            } else {
                return;
            }
        }
    }

    room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_index;

    if (entity->creature.pending_turn_updates > 0) {
        if (entity->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_monster_move(self_object, motion, sprite, entity);
            return;
        }
        if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
                (move_actor_after_in_turn_order(entity,
                    NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0)) {
                return;
            }
            if (resolve_monster_turn_choice(self_object, motion, sprite, 0) == 0) {
                return;
            }
            entity->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
                choose_monster_move(self_object, motion, sprite, entity);
                return;
            }
        }

        switch (entity->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if ((entity->creature.action_flags & ACTOR_ACTION_CODE_MASK) == TURN_ACTION_SPECIAL) {
                spin_choice_flags = self_object->action_state_flags | MANDARA_SPIN_CHOSEN;
            } else {
                spin_choice_flags = self_object->action_state_flags & ~MANDARA_SPIN_CHOSEN;
            }
            self_object->action_state_flags = spin_choice_flags;
            if (try_begin_mandara_attack_or_spin(self_object, motion, sprite, entity) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_mandara_attack_or_spin(self_object, motion, sprite, entity);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            s16 facing;

            facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y,
                &facing_flags);
            entity->creature.facing = facing;
            if (primary_actor_record->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(self_object, motion, sprite, mandara_spell_direction_frames, update_mandara_behavior);
                return;
            }
        }
        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(entity);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(self_object, motion, sprite, mandara_spell_direction_frames, update_mandara_behavior);
            return;

        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_monster_move(self_object, motion, sprite, entity);
            return;
        }
    }

    state_flags =
        entity->creature.state_flags;
    if (!(state_flags & ACTOR_PLAYER_SIDE)) {
        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            u32 facing_blockers =
                state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED);
            if (!facing_blockers) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    entity->creature.facing = get_rounded_facing_and_rounding_flag(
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
            SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, entity->creature.facing);
        }
    }

}
