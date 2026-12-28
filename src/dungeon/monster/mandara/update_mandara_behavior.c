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


/* Selects movement, attacks, and spells from actor status, including a timed directional particle
 * sequence. */
void update_mandara_behavior(ActorRecord *self_object, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    u32 final_flags;
    ObjectNodeHeader *previous_node;
    void *previous_body;
    ActorRecord *previous_actor;
    u16 initial_flags = g_dungeon_status.flags;
    void *post_current;
    u8 *post_table;
    u16 scratch;
    s8 result;
    u32 case_flags;

    if (initial_flags & TURN_ACTORS_MOVE) {
        self_object->action_id = ACTOR_STATE_NO_OP;
        advance_stored_entity_path(self_object, motion, sprite, entity);
        return;
    }

    if (entity->creature.mp == 0) {
        void *table;

        begin_actor_out_of_mp(self_object, motion, sprite, entity);
        table = mandara_sleep_direction_frames;
        post_current = sprite->frameTable;
        post_table = table;
        if (post_current != post_table) {
            u32 post_index;

            sprite->frameTable = post_table;
            post_index = VIEW_DIRECTION(entity->creature.facing);
            select_sprite_entry(sprite,
                post_table[post_index],
                0);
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
            case 0:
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

            case 1:
            {
                u16 timer = --self_object->action_data.halves.high;
                if ((s16)timer <= 0 ||
                    entity->creature.hp_delta != 0) {
                    g_dungeon_status.activity_counts.parts.pending_action_count--;
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                    set_record_integer_tile_center(motion,
                        sprite->tile_x, sprite->tile_y);
                    entity->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
                    self_object->tail.scratch.mandara.phase = 0;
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

            case 2:
            {
                s16 old_timer;
                s32 scale;
                ObjectNodeHeader *object;
                MandaraParticleBody *particle;
                SpriteFrameState *part;
                ObjectPosition *payload;
                u32 color;
                u32 payload_word;
                void *texture_word;

                motion->velocity_x.v =
                    dir_step_x[entity->creature.movement_facing >> DIRECTION_SHIFT] << 16;
                motion->velocity_y.v =
                    dir_step_y[entity->creature.movement_facing >> DIRECTION_SHIFT] << 16;
                scale = rsin(self_object->action_data.halves.high << 8);
                motion->velocity_x.v = motion->velocity_x.v +
                    (motion->velocity_x.v * scale >> 9);
                scale = rsin(self_object->action_data.halves.high << 8);
                motion->velocity_y.v = motion->velocity_y.v +
                    (motion->velocity_y.v * scale >> 9);

                object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (object != 0) {
                    register_node(object, project_sprite_chain);
                    payload = object->position;
                    object->update_callback = retire_finished_sprite_effect;
                    part = object->sprite;
                    payload->x.v = motion->x.v;
                    payload = object->position;
                    payload->y.v = motion->y.v;
                    payload = object->position;
                    payload_word = motion->z.v;
                    color = 0x00800000;
                    payload->z.v = payload_word;
                    part->scale_x = part->scale_y = ONE;
                    part->tpage_abr = 0;
                    part->frame_entry = &secondary_sprite;
                    part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    texture_word = secondary_sprite.source;
                    color |= 0x8080;
                    part->frame_index = 0;
                    part->frame_ticks = 0;
                    part->color.word = color;
                    part->source = texture_word;
                    particle = NODE_BODY(object);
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

            case 3:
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

            case 4:
            {
                s32 x;
                s32 y;
                s32 coord;
                s32 coord_2;
                s32 current_y;
                s32 current_x;

                coord_2 = tile_origin(sprite->tile_x);
                current_x = motion->x.w.i - TILE_SIZE / 2;
                x = coord_2 - current_x;
                motion->velocity_x.v = (x << 15) >> 1;
                coord = tile_origin(sprite->tile_y);
                current_y = motion->y.w.i - TILE_SIZE / 2;
                y = coord - current_y;
                motion->velocity_y.v = (y << 15) >> 1;
                self_object->action_data.halves.high--;
                if (self_object->action_data.halves.high <= 0) {
                    g_dungeon_status.activity_counts.parts.pending_action_count--;
                    motion->velocity_x.v = motion->velocity_y.v = 0;
                    set_record_integer_tile_center(motion,
                        sprite->tile_x, sprite->tile_y);
                    entity->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
                    entity->creature.facing = self_object->tail.scratch.mandara.saved_facing;
                    SELECT_VIEW_FRAMES(sprite, mandara_direction_frames, entity->creature.facing);
                    self_object->tail.scratch.mandara.phase = 0;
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

    result = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = result;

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
                    (previous_node = primary_actor_record->creature.previous_actor_header,
                    previous_body = NODE_BODY(previous_node), previous_actor = previous_body)) != 0)) {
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
                case_flags = self_object->action_state_flags | MANDARA_SPIN_CHOSEN;
            } else {
                case_flags = self_object->action_state_flags & ~MANDARA_SPIN_CHOSEN;
            }
            self_object->action_state_flags = case_flags;
            if (try_begin_mandara_attack_or_spin(self_object, motion, sprite, entity) != 0) {
                return;
            }
            begin_mandara_attack_or_spin(self_object, motion, sprite, entity);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            s16 next_position;
            ActorRecord *status_object;

            next_position = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y,
                &scratch);
            status_object = primary_actor_record;
            entity->creature.facing = next_position;
            if (status_object->action_id == ACTOR_STATE_ATTACK) {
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

    final_flags =
        entity->creature.state_flags;
    if (!(final_flags & ACTOR_PLAYER_SIDE)) {
        if ((result < 0) || !(dungeon_rooms[result].flags & ROOM_HOLY_BEAM)) {
            u32 final_mask =
                final_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED);
            if (!final_mask) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    entity->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &scratch);
                }
            }
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
        !(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
        post_current =
            sprite->frameTable;
        post_table = mandara_direction_frames;
        if (post_current != post_table) {
            u32 post_index;

            sprite->frameTable = post_table;
            post_index = VIEW_DIRECTION(entity->creature.facing);
            select_sprite_entry(sprite,
                post_table[post_index],
                0);
        }
    }

}
