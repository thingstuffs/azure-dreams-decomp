#include "dungeon/monster/kewne.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/glacier/projected_depth.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "slus.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"




#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/monster/glacier/direction_frames.h"

#include "dungeon/monster/glacier.h"

#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/modules.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/glacier_frames.h"
#include "dungeon/monster/saber.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/action_entries.h"
#include "dungeon/monster/dragon/transition_effect.h"




/* Dispatches Glacier's movement, attacks, spells, and turn processing, adding timed idle gestures and an
 * attached effect. */
void update_glacier_actor_behavior(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s8 room_id;
    u16 facing_flags;
    SVECTOR spawn_offset;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(actor, motion, sprite, entity);
        return;
    }

    if (entity->creature.mp == 0) {
        begin_actor_out_of_mp(actor, motion, sprite, entity);
        if (sprite->frameTable != glacier_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, glacier_reset_direction_frames, entity->creature.facing);
            return;
        }
        return;
    }

    if (entity->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == glacier_sleep_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            entity->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor, motion, sprite, glacier_reset_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, motion, sprite, entity);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != glacier_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, glacier_direction_frames, entity->creature.facing);
            }
            actor->action_count = 0;
            actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
            actor->action_id = ACTOR_STATE_NO_OP;
        }

        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (entity->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(actor, motion, sprite, glacier_hurt_direction_frames)) {
            return;
        }

        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, motion, sprite, entity);
            func_8017412C(actor, motion, sprite, entity);
            return;
        }

        if (can_entity_gain_level(entity) != 0) {
            apply_pending_actor_level_up(actor, motion, sprite, entity);
        }
    }

    room_id = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (entity->creature.pending_turn_updates > 0) {
        if (entity->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_monster_move(actor, motion, sprite, entity);
            return;
        }
        if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                if (move_actor_after_in_turn_order(entity,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(actor, motion, sprite, 0) == 0) {
                return;
            }
            entity->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
                choose_monster_move(actor, motion, sprite, entity);
                return;
            }
        }

        switch (entity->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (try_monster_attack(actor, motion, sprite, entity) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_monster_attack(actor, motion, sprite, entity);
            return;

        case TURN_ACTION_SPECIAL:
            begin_monster_special_action(actor, motion, sprite, entity);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            s16 heading;

            heading = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y,
                &facing_flags);
            entity->creature.facing = heading;
            if (primary_actor_record->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(actor, motion, sprite, glacier_spell_direction_frames, update_glacier_actor_behavior);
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
            begin_actor_spell_action(actor, motion, sprite, glacier_spell_direction_frames, update_glacier_actor_behavior);
            return;
        default:
            choose_monster_move(actor, motion, sprite, entity);
            return;
        }
    }

    if (!(entity->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        if ((room_id < 0) || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
            if (!(entity->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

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

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    if (entity->creature.state_flags & ACTOR_PARALYZED) {
        return;
    }

    if (sprite->frameTable != glacier_direction_frames) {
        if (sprite->frameTable != glacier_alt_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, glacier_direction_frames, entity->creature.facing);
            actor->action_count = 0;
            actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
        }
    }

    if (sprite->frameTable == glacier_direction_frames) {
        s16 idle_timer = actor->action_count++;
        if (idle_timer >= actor->action_work.parts.ticks) {
            ObjectNodeHeader *idle_effect;
            GlacierProjectedDepthBody *depth_body;

            SELECT_VIEW_FRAMES(sprite, glacier_alt_direction_frames, entity->creature.facing);
            advance_sprite_animation_and_textures(sprite);

            idle_effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (idle_effect != 0) {
                SpriteFrameState *actor_sprite;
                SpriteFrameState *object_sprite;

                initialize_depth_sprite_object(idle_effect, actor, motion);
                idle_effect->update_callback = apply_relative_projected_depth;
                depth_body = NODE_BODY(idle_effect);
                depth_body->reference_position = motion;
                depth_body->facing = entity->creature.facing;

                actor_sprite = NODE_HEADER(actor)->sprite;

                if (get_sprite_attachment_offset(
                        actor_sprite->source, actor_sprite, &spawn_offset, GLACIER_DEPTH_ATTACHMENT)) {
                    ObjectPosition *object_position = idle_effect->position;

                    object_position->x.w.i += spawn_offset.vx;
                    object_position->y.w.i += spawn_offset.vy;
                    object_position->z.w.i += spawn_offset.vz;
                }
                object_sprite = idle_effect->sprite;
                object_sprite->flags |= SPRITE_HIDDEN;
                select_record_entry_and_value(object_sprite, &secondary_sprite, 0);
            }
        }
    }

    if (sprite->frameTable == glacier_alt_direction_frames &&
        (sprite->flags & SPRITE_ANIM_DONE)) {
        SELECT_VIEW_FRAMES(sprite, glacier_direction_frames, entity->creature.facing);
        actor->action_count = 0;
        actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
    }
}
