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

/* Update an actor's dungeon actions, status, facing, and animation. */
/* Dispatches Golem's movement, attacks, spells, and turn processing, creating a sprite copy for its
 * alternate mode. */
void update_golem_actor_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 heading_flags;
    s32 tile_index;
    u32 state;
    u32 active_state;
    u32 idle_state;
    u8 *active_anims;
    u8 *anim_entry;
    void *anim_sprite;

    if ((body->tail.scratch.golem.action.parts.effect_state == 0) && (g_dungeon_status.flags & TURN_ACTORS_MOVE)) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(body, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        consume_pending_flag(body, actor);
        advance_actor_pending_action(body, position, sprite, actor);
        if (sprite->frameTable == golem_alt_direction_frames) {
            return;
        }
        sprite->frameTable = golem_frame_set_2;
        select_sprite_entry(sprite,
            golem_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == golem_alt_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        consume_pending_flag(body, actor);
        if (reset_actor_action_state(body, position, sprite, golem_frame_set_2)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        state = body->action_id;
        active_state = GOLEM_STATE_CHARGED;
        idle_state = 14;
        if (state != active_state && body->tail.scratch.golem.action.parts.effect_state != 0) {
            u8 *active_table = golem_frame_set_3;
            if (sprite->frameTable != active_table) {
                create_copied_render_object(body, position, sprite);
                sprite->frameTable = active_table;
                select_sprite_entry(sprite,
                    active_table[VIEW_DIRECTION(actor->facing)],
                    0);
            }
            body->action_id = active_state;
        } else {
            state = body->action_id;
            idle_state = ACTOR_STATE_NO_OP;
            if (state != idle_state) {
                if (body->tail.scratch.golem.action.parts.effect_state == 0) {
                    u8 *idle_table = golem_direction_frames;
                    if (sprite->frameTable != idle_table) {
                        sprite->frameTable = idle_table;
                        select_sprite_entry(sprite,
                            idle_table[VIEW_DIRECTION(actor->facing)],
                            0);
                    }
                    body->action_id = idle_state;
                }
            }
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, &golem_ready_action_frames)) {
                return;
            }
        }
        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            func_80174698(body, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(body, position, sprite, actor);
        }
    tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_index;
    } else {
    tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_index;
    }

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y)) &&
            (body->tail.scratch.golem.action.parts.effect_state == 0)) {
            consume_pending_flag(body, actor);
            update_actor_movement_and_tile_position(body, position, sprite, actor);
            return;
        }

        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(actor,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (body->tail.scratch.golem.action.parts.effect_state == 0) {
                if ((s16)func_801727D8(body, position, sprite, 0) == 0) {
                    return;
                }
            }
            actor->action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
                update_actor_movement_and_tile_position(body, position, sprite, actor);
                if (body->tail.scratch.golem.action.parts.effect_state != 0) {
                    consume_pending_flag(body, actor);
                }
                return;
            }
        }

        switch ((actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1) {
        case TURN_ACTION_WAIT - 1:
            if (consume_pending_flag(body, actor) == 0) {
                update_actor_status_and_mp(actor);
                return;
            }
            sprite->frameTable = golem_direction_frames;
            select_sprite_entry(sprite,
                golem_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_MOVE - 1:
            update_actor_movement_and_tile_position(body, position, sprite, actor);
            consume_pending_flag(body, actor);
            return;

        case TURN_ACTION_ATTACK - 1:
            consume_pending_flag(body, actor);
            if (attempt_actor_action_and_display(body, position, sprite, actor) != 0) {
                return;
            }
            begin_golem_attack(body, position, sprite, actor);
            return;

        case TURN_ACTION_SPECIAL - 1:
            if (body->tail.scratch.golem.action.parts.effect_state != 0) {
                if (actor->flags1C & ACTOR_CONFUSED) {
                    s32 turn_flags = actor->flags14;
                    if ((turn_flags & ACTOR_CONFUSION_ROLLED) == 0) {
                        actor->flags14 = turn_flags | ACTOR_CONFUSION_ROLLED;
                        actor->facing +=
                            (generate_random_value() & 7) << 9;
                    }
                }
                begin_golem_charged_punch(body, position, sprite, actor);
                return;
            }
            begin_golem_charge(body, position, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1 - 1:
        case TURN_ACTION_COMBINED_2 - 1:
        case TURN_ACTION_COMBINED_3 - 1:
        {
            s16 heading;
            ActorRecord *leader;

            heading = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &heading_flags);
            leader = primary_actor_record;
            actor->facing = heading;
            if (leader->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(actor);
                return;
            }
        }

        /* fallthrough */
        case TURN_ACTION_ABILITY_1 - 1:
        case TURN_ACTION_ABILITY_2 - 1:
        case TURN_ACTION_ABILITY_3 - 1:
            consume_pending_flag(body, actor);
            begin_actor_spell_action(body, position, sprite, &golem_spell_direction_frames, update_golem_actor_behavior);
            return;

        default:
            update_actor_movement_and_tile_position(body, position, sprite, actor);
            if (body->tail.scratch.golem.action.parts.effect_state != 0) {
                consume_pending_flag(body, actor);
            }
            return;
        }
    } else {
        if (body->tail.scratch.golem.action.parts.effect_state == 0) {
            u32 flags = actor->flags1C;
            if (!(flags & ACTOR_PLAYER_SIDE)) {
                if (!((s8)tile_index >= 0 && (dungeon_rooms[(s8)tile_index].flags & ROOM_HOLY_BEAM)) && !(flags & (ACTOR_CONFUSED | ACTOR_PARALYZED | ACTOR_BLIND))) {
                    if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                        actor->facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y, &heading_flags);
                    }
                }
            } else if ((s16)get_entity_effect_value(actor, STATUS_PARALYSIS) == 0) {
                if (primary_actor_record->action_id == PLAYER_STATE_IDLE_POSE) {
                    advance_timed_directional_reset(body, position, sprite, actor);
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
        active_anims = golem_frame_set_3;
        if (sprite->frameTable == active_anims) {
            return;
        }
        create_copied_render_object(body, position, sprite);
        sprite->frameTable = active_anims;
        anim_sprite = sprite;
        anim_entry = active_anims + VIEW_DIRECTION(actor->facing);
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
        anim_entry = &idle_anims[VIEW_DIRECTION(actor->facing)];
    }

    select_sprite_entry(anim_sprite, *anim_entry, 0);
}
