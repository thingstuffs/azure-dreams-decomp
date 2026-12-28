#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/monster/barong.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/modules.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/barong_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/* Selects Barong's movement, attacks, spells and, for TURN_ACTION_SPECIAL, its item replacement, and restores its
 * idle frames. */
void update_barong_turn_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *anim_table;
    s8 room_id;
    u16 distance;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        void *current_anim;

        begin_actor_out_of_mp(body, position, sprite, actor);
        current_anim = sprite->frameTable;
        sprite->frameTable = current_anim;
        if (current_anim != barong_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, barong_reset_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == barong_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, barong_reset_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            u8 idle_state = ACTOR_STATE_NO_OP;

            anim_table = barong_direction_frames;
            if (sprite->frameTable != anim_table) {
                SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            }
            body->action_count = 0;
            body->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
            body->action_id = idle_state;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, barong_hurt_direction_frames)) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            u8 *event_table;
            u8 *anim_entry;
            SpriteFrameState *anim_sprite;
            s32 direction_index;

            begin_carried_actor_state(body, position, sprite, actor);
            func_8017430C(body, position, sprite, actor);
            event_table = barong_frame_set_1;
            sprite->frameTable = event_table;
            direction_index = VIEW_DIRECTION(actor->creature.facing);
            anim_sprite = sprite;
            anim_entry = event_table + direction_index;
            select_sprite_entry(anim_sprite, anim_entry[0], 0);
            body->height_offset.value = 0;
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (actor->creature.pending_turn_updates > 0) {
        u16 action_flags;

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
            action_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                choose_monster_move(body, position, sprite, actor);
                return;
            }
        }

        action_flags = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_flags) {
        case TURN_ACTION_ATTACK:
            if (try_monster_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_monster_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_SPECIAL:
            begin_barong_item_replacement(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            ActorRecord *player;
            s16 heading;

            heading = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y,
                &distance);
            player = primary_actor_record;
            actor->creature.facing = heading;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, barong_spell_direction_frames, update_barong_turn_action);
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
            begin_actor_spell_action(body, position, sprite, barong_spell_direction_frames, update_barong_turn_action);
            return;

        default:
            choose_monster_move(body, position, sprite, actor);
            return;
        }
    } else if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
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
    anim_table = barong_direction_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }
    SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
}
