#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/golem.h"
#include "engine/graphics.h"
#include "dungeon/actor/motion.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/golem_frames.h"





#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/room_flags.h"

/* Updates the Golem: moves it, reacts to pushes and hits and takes its turn. While it is charged, it shows its
 * charged frames with an extra additive sprite. */
void update_golem_actor_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 heading_flags;
    s32 tile_index;
    u32 state;
    u32 active_state;
    u32 idle_state;
    u8 *active_anims;
    u8 *anim_entry;
    SpriteFrameState *anim_sprite;

    if ((body->tail.scratch.golem.action.parts.effect_state == 0) && (g_dungeon_status.flags & TURN_ACTORS_MOVE)) {
        body->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        consume_golem_charge(body, actor);
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == golem_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, golem_reset_direction_frames, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == golem_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        consume_golem_charge(body, actor);
        if (try_begin_actor_sleep(body, position, sprite, golem_reset_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        state = body->action_id;
        active_state = GOLEM_STATE_CHARGED;
        idle_state = 14;
        if (state != active_state && body->tail.scratch.golem.action.parts.effect_state != 0) {
            u8 *active_table = golem_charged_direction_frames;
            if (sprite->frameTable != active_table) {
                create_golem_charge_sprite(body, position, sprite);
                SELECT_VIEW_FRAMES(sprite, active_table, actor->creature.facing);
            }
            body->action_id = active_state;
        } else {
            state = body->action_id;
            idle_state = ACTOR_STATE_NO_OP;
            if (state != idle_state) {
                if (body->tail.scratch.golem.action.parts.effect_state == 0) {
                    u8 *idle_table = golem_direction_frames;
                    if (sprite->frameTable != idle_table) {
                        SELECT_VIEW_FRAMES(sprite, idle_table, actor->creature.facing);
                    }
                    body->action_id = idle_state;
                }
            }
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, golem_hurt_direction_frames)) {
                return;
            }
        }
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            func_80174698(body, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
        tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
        sprite->room_index = tile_index;
    } else {
        tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
        sprite->room_index = tile_index;
    }

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y)) &&
            (body->tail.scratch.golem.action.parts.effect_state == 0)) {
            consume_golem_charge(body, actor);
            choose_monster_move_reaiming_while_pending(body, position, sprite, actor);
            return;
        }

        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (body->tail.scratch.golem.action.parts.effect_state == 0) {
                if (func_801727D8(body, position, sprite, 0) == 0) {
                    return;
                }
            }
            actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                choose_monster_move_reaiming_while_pending(body, position, sprite, actor);
                if (body->tail.scratch.golem.action.parts.effect_state != 0) {
                    consume_golem_charge(body, actor);
                }
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_WAIT:
            if (consume_golem_charge(body, actor) == 0) {
                update_actor_status_and_mp(actor);
                return;
            }
            SELECT_VIEW_FRAMES(sprite, golem_direction_frames, actor->creature.facing);
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_MOVE:
            choose_monster_move_reaiming_while_pending(body, position, sprite, actor);
            consume_golem_charge(body, actor);
            return;

        case TURN_ACTION_ATTACK:
            consume_golem_charge(body, actor);
            if (try_golem_front_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_golem_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_SPECIAL:
            if (body->tail.scratch.golem.action.parts.effect_state != 0) {
                if (actor->creature.state_flags & ACTOR_CONFUSED) {
                    s32 turn_flags = actor->creature.property_flags;
                    if ((turn_flags & ACTOR_CONFUSION_ROLLED) == 0) {
                        actor->creature.property_flags = turn_flags | ACTOR_CONFUSION_ROLLED;
                        actor->creature.facing +=
                            (generate_random_value() & 7) << 9;
                    }
                }
                begin_golem_charged_punch(body, position, sprite, actor);
                return;
            }
            begin_golem_charge(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            s16 heading;
            ActorRecord *leader;

            heading = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &heading_flags);
            leader = primary_actor_record;
            actor->creature.facing = heading;
            if (leader->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(actor);
                return;
            }
        }

        /* fallthrough */
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            consume_golem_charge(body, actor);
            begin_actor_spell_action(body, position, sprite, golem_spell_direction_frames, update_golem_actor_behavior);
            return;

        default:
            choose_monster_move_reaiming_while_pending(body, position, sprite, actor);
            if (body->tail.scratch.golem.action.parts.effect_state != 0) {
                consume_golem_charge(body, actor);
            }
            return;
        }
    } else {
        if (body->tail.scratch.golem.action.parts.effect_state == 0) {
            u32 flags = actor->creature.state_flags;
            if (!(flags & ACTOR_PLAYER_SIDE)) {
                if (!((s8)tile_index >= 0 && (dungeon_rooms[(s8)tile_index].flags & ROOM_HOLY_BEAM)) && !(flags & (ACTOR_CONFUSED | ACTOR_PARALYZED | ACTOR_BLIND))) {
                    if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y, &heading_flags);
                    }
                }
            } else if (get_entity_effect_value(&actor->creature, STATUS_PARALYSIS) == 0) {
                if (primary_actor_record->action_id == PLAYER_STATE_IDLE_POSE) {
                    begin_golem_idle_pose_after_delay(body, position, sprite, actor);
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
    if (body->tail.scratch.golem.action.parts.effect_state != 0) {
        active_anims = golem_charged_direction_frames;
        if (sprite->frameTable == active_anims) {
            return;
        }
        create_golem_charge_sprite(body, position, sprite);
        sprite->frameTable = active_anims;
        anim_sprite = sprite;
        anim_entry = active_anims + VIEW_DIRECTION(actor->creature.facing);
    } else {
        void *current_anims;
        u8 *idle_anims;

        current_anims = sprite->frameTable;
        idle_anims = golem_direction_frames;
        if (current_anims == idle_anims) {
            return;
        }

        sprite->frameTable = idle_anims;
        anim_sprite = sprite;
        anim_entry = &idle_anims[VIEW_DIRECTION(actor->creature.facing)];
    }

    select_sprite_entry(anim_sprite, *anim_entry, 0);
}
