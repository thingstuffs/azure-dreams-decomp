#include "dungeon/monster/noise/move_fade_and_accelerate_effect.h"
#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "dungeon/modules.h"
#include "dungeon/monster/noise_frames.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/* Update the actor's dungeon behavior, facing, and directional animation. */
void update_noise_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 *anim_table;
    s8 room_id;
    u16 direction_flags;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(body, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        advance_actor_pending_action(body, position, sprite, actor);
        if (sprite->frameTable != noise_frame_set) {
            sprite->frameTable = noise_frame_set_3;
            select_sprite_entry(sprite,
                noise_frame_set_3[VIEW_DIRECTION(actor->facing)],
                0);
            return;
        }
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == noise_frame_set) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite, noise_frame_set_3)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        u8 idle_state;

        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        idle_state = ACTOR_STATE_NO_OP;
        if (body->action_id != idle_state) {
            anim_table = noise_direction_frames;
            if (sprite->frameTable != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(sprite,
                    anim_table[VIEW_DIRECTION(actor->facing)],
                    0);
            }
            body->action_count = 0;
            body->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
            body->action_id = idle_state;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, noise_hurt_direction_frames)) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            func_80174598(body, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(body, position, sprite, actor);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (actor->pending_turn_updates > 0) {

        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (!( (sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y))) {
            if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                    if (check_entity_relation(actor,
                            NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (relink_hikewne_path(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->action_flags |=
                    ACTOR_ACTION_AUTOMATIC;
            }

            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
                case TURN_ACTION_ATTACK:
                    if (try_dragon_attack(body, position, sprite, actor) != 0) {
                        return;
                    }
                    begin_dragon_attack(body, position, sprite, actor);
                    return;

                case TURN_ACTION_SPECIAL:
                    begin_noise_play_flute(body, position, sprite, actor);
                    return;

                case TURN_ACTION_COMBINED_1:
                case TURN_ACTION_COMBINED_2:
                case TURN_ACTION_COMBINED_3:
                {
                    ActorRecord *player;
                    s16 facing_angle;

                    facing_angle = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &direction_flags);
                    player = primary_actor_record;
                    actor->facing = facing_angle;
                    if (player->action_id == ACTOR_STATE_ATTACK) {
                        begin_actor_spell_action(body, position, sprite, noise_spell_frame_set, noise_ability_resume_address);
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
                    begin_actor_spell_action(body, position, sprite, noise_spell_frame_set, noise_ability_resume_address);
                    return;

                case TURN_ACTION_MOVE:
                default:
                    break;
                }
            }
        }
        choose_block_move_slot_a(body, position, sprite, actor);
        return;
    } else if (!(actor->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &direction_flags);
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
    anim_table = noise_direction_frames;
    if (sprite->frameTable == anim_table) {
        return;
    }
    sprite->frameTable = anim_table;
    select_sprite_entry(sprite,
        anim_table[VIEW_DIRECTION(actor->facing)],
        0);
}
