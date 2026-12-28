#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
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
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/actor_status_flags_g00165.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/death_frames.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"



/* Update actor animation, facing, and action dispatch from dungeon state. */
/* Dispatches Death's movement, attacks, spells, and turn processing, resetting its vertical animation
 * offsets on return to idle. */
void dispatch_death_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *anim_table_2;
    s32 motion_value_2;
    u16 direction_aux;
    s8 room_id;
    u16 action_state;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_entity_path_state(body, position, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        u8 *anim_table;

        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == death_sleep_direction_frames) {
            return;
        }
        anim_table = death_reset_direction_frames;
        SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == death_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, death_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        void *current_anim;
        u8 *anim_table;
        s32 motion_value_3;

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            current_anim = sprite->frameTable;
            anim_table = death_direction_frames;
            if (current_anim != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(sprite,
                    anim_table[VIEW_DIRECTION(actor->creature.facing)],
                    1);
                sprite->frame_ticks = 1;
                motion_value_3 = body->action_data.height;
                body->action_data.halves.high = 0;
                body->tail.scratch.death.unk_B8 = 0;
                body->tail.scratch.death.velocity = 0;
                body->tail.scratch.death.acceleration = 0;
                body->tail.scratch.death.saved_motion = motion_value_3;
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        actor->creature.state_flags |= ACTOR_HOVERING;

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, death_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            u16 base_offset;
            u16 offset_delta;
            s32 motion_value;

            begin_carried_actor_state(body, position, sprite, actor);
            base_offset = body->height_offset.parts.high;
            offset_delta = body->action_data.halves.high;
            motion_value = body->action_data.height;
            body->action_data.halves.high = 0;
            body->tail.scratch.death.unk_B8 = 0;
            body->tail.scratch.death.velocity = 0;
            body->tail.scratch.death.acceleration = 0;
            body->height_offset.parts.high = base_offset - offset_delta;
            body->tail.scratch.death.saved_motion = motion_value;
            func_801743F0(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_hovering_monster_move(body, position, sprite, actor);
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
            action_state = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_state;
            if (!(action_state & ACTOR_ACTION_PENDING)) {
                choose_hovering_monster_move(body, position, sprite, actor);
                return;
            }
        }

        action_state = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_state) {

        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_death_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_death_attack(body, position, sprite, actor);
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
                &direction_aux);
            player = primary_actor_record;
            actor->creature.facing = heading;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, death_spell_direction_frames, dispatch_death_actions);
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
            begin_actor_spell_action(body, position, sprite, death_spell_direction_frames, dispatch_death_actions);
            return;

        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_hovering_monster_move(body, position, sprite, actor);
            return;
        }
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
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
                        &direction_aux);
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
    anim_table_2 = death_direction_frames;

    if (sprite->frameTable != anim_table_2) {
        sprite->frameTable = anim_table_2;
        select_sprite_entry(sprite,
            anim_table_2[VIEW_DIRECTION(actor->creature.facing)],
            1);
        sprite->frame_ticks = 1;
        motion_value_2 = body->action_data.height;
        body->action_data.halves.high = 0;
        body->tail.scratch.death.unk_B8 = 0;
        body->tail.scratch.death.velocity = 0;
        body->tail.scratch.death.acceleration = 0;
        body->tail.scratch.death.saved_motion = motion_value_2;
    }
}
