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
void update_glacier_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s8 room_id;
    u16 facing_flags;
    SVECTOR spawn_offset;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != glacier_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, glacier_reset_direction_frames, actor->creature.facing);
            return;
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == glacier_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = NULL;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, glacier_reset_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != glacier_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, glacier_direction_frames, actor->creature.facing);
            }
            body->action_count = 0;
            body->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(body, position, sprite, glacier_hurt_direction_frames)) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_carried_monster(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }

    room_id = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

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
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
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
            if (try_monster_attack(body, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_monster_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_SPECIAL:
            begin_monster_special_action(body, position, sprite, actor);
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
            actor->creature.facing = heading;
            if (primary_actor_record->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, glacier_spell_direction_frames, update_glacier_turn);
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
            begin_actor_spell_action(body, position, sprite, glacier_spell_direction_frames, update_glacier_turn);
            return;
        default:
            choose_monster_move(body, position, sprite, actor);
            return;
        }
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        if ((room_id < 0) || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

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

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    if (actor->creature.state_flags & ACTOR_PARALYZED) {
        return;
    }

    if (sprite->frameTable != glacier_direction_frames) {
        if (sprite->frameTable != glacier_alt_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, glacier_direction_frames, actor->creature.facing);
            body->action_count = 0;
            body->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
        }
    }

    if (sprite->frameTable == glacier_direction_frames) {
        s16 idle_timer = body->action_count++;
        if (idle_timer >= body->action_work.parts.ticks) {
            ObjectNodeHeader *idle_effect;
            GlacierProjectedDepthBody *depth_body;

            SELECT_VIEW_FRAMES(sprite, glacier_alt_direction_frames, actor->creature.facing);
            advance_sprite_animation_and_textures(sprite);

            idle_effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (idle_effect != NULL) {
                SpriteFrameState *actor_sprite;
                SpriteFrameState *object_sprite;

                init_depth_sprite_object(idle_effect, body, position);
                idle_effect->update_callback = apply_relative_projected_depth;
                depth_body = NODE_BODY(idle_effect);
                depth_body->reference_position = position;
                depth_body->facing = actor->creature.facing;

                actor_sprite = NODE_HEADER(body)->sprite;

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
        SELECT_VIEW_FRAMES(sprite, glacier_direction_frames, actor->creature.facing);
        body->action_count = 0;
        body->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
    }
}
