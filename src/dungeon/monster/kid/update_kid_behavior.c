#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/kid.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/kid_frames.h"


#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/callback.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Updates a dungeon actor's state, animation, and facing direction. */
void update_kid_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 direction_aux;
    s8 room_id;
    u16 action_state;
    u32 dungeon_flags = g_dungeon_status.flags;

    if (dungeon_flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_stored_actor_path(actor, position, sprite, entity);
        return;
    }

    if (entity->creature.mp == 0) {
        u8 *anim_table;

        begin_actor_out_of_mp(actor, position, sprite, entity);
        if (sprite->frameTable == kid_sleep_direction_frames) {
            return;
        }
        anim_table = kid_reset_direction_frames;
        SELECT_VIEW_FRAMES(sprite, anim_table, entity->creature.facing);
        return;
    }

    if (entity->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == kid_wake_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            entity->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor, position, sprite, kid_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            actor->action_id = ACTOR_STATE_NO_OP;
        }

        if ((sprite->frameTable != kid_direction_frames) &&
            (sprite->frameTable != kid_alt_direction_frames)) {
            u8 *anim_table = kid_direction_frames;

            actor->tail.scratch.kid.bob_frame = 0;
            sprite->frameTable = anim_table;
            select_sprite_entry(sprite,
                anim_table[VIEW_DIRECTION(entity->creature.facing)],
                actor->tail.scratch.kid.bob_frame);
        }

        entity->creature.state_flags |= ACTOR_HOVERING;
        actor->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (entity->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, position, sprite, kid_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, position, sprite, entity);
            actor->tail.scratch.kid.bob_frame = 0;
            func_80174218(actor, position, sprite, entity);
            return;
        }

        if (can_entity_gain_level(entity) != 0) {
            if (apply_pending_actor_level_up(actor, position, sprite, entity) != 0) {
                wait_to_begin_monster_replacement(actor, position, sprite, entity);
            }
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (entity->creature.pending_turn_updates > 0) {
        if (entity->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            select_zu_movement(actor, position, sprite, entity);
            return;
        }
        if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                if (move_actor_after_in_turn_order(entity,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(actor, position, sprite, 0) == 0) {
                return;
            }
            action_state = entity->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            entity->creature.action_flags = action_state;
            if (!(action_state & ACTOR_ACTION_PENDING)) {
                select_zu_movement(actor, position, sprite, entity);
                return;
            }
        }

        switch (entity->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_monster_attack(actor, position, sprite, entity) != 0) {
                return;
            }
            begin_monster_attack_without_gravity_in_current_frames(actor, position, sprite, entity);
            return;

        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(entity);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            ActorRecord *player;
            s16 direction;

            direction = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
            player = primary_actor_record;
            entity->creature.facing = direction;
            if (player->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(entity);
                return;
            }
        }

        /* fallthrough */
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
        {
            void *anim_table;

            if (sprite->frameTable == kid_direction_frames) {
                anim_table = kid_spell_direction_frames;
            } else {
                anim_table = kid_alt_spell_direction_frames;
            }
            begin_actor_spell_action(actor, position, sprite, anim_table, update_kid_behavior);
            return;
        }

        default:
            select_zu_movement(actor, position, sprite, entity);
            return;
        }
    }

    if (!(entity->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(entity->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    entity->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
                }
            }
        }
    }
}
