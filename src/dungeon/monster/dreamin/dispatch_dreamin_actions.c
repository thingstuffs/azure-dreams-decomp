#include "dungeon/monster/kewne.h"
#include "dungeon/monster/action_continuations.h"
#include "dungeon/monster/grineut/path_motion.h"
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
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state.h"


#include "dungeon/monster/dreamin.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/modules.h"
#include "dungeon/level.h"
#include "dungeon/monster/dreamin_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Dispatch actor behavior and update its facing animation from dungeon state. */
void dispatch_dreamin_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    s32 initial_flags;
    s32 flags;
    s32 result;
    s32 action_kind;
    s32 entry_index;
    DungeonRoom *entry_base;
    DungeonRoom *entry;
    ActorRecord *player;
    s16 distance;

    dungeon_status = &g_dungeon_status;
    if (dungeon_status->flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(body, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        advance_actor_pending_action(body, position, sprite, actor);
    } else {
        initial_flags = actor->flags1C;
        actor->flags1C = initial_flags & ~ACTOR_ASLEEP;

        if ((dungeon_status->flags & TURN_ACTORS_CHOOSE) == 0) {
            if (initial_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (body->action_id != ACTOR_STATE_NO_OP) {
                if (sprite->frameTable != dreamin_direction_frames) {
                    sprite->frameTable = dreamin_direction_frames;
                    select_sprite_entry(
                        sprite,
                        dreamin_direction_frames[VIEW_DIRECTION(actor->facing)],
                        0);
                }
                body->action_id = ACTOR_STATE_NO_OP;
            }

            body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

            if (actor->hp_delta != 0) {
                if (begin_ready_actor_directional_action(body, position, sprite, dreamin_frame_set_1) != 0) {
                    return;
                }
            }

            if (actor->flags1C & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, sprite, actor);
                update_kewne_parent_motion(body, position, sprite, actor);
                return;
            }

            if (can_entity_gain_level(actor) != 0) {
                process_selected_actor_record(body, position, sprite, actor);
            }
        }

        result = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
        sprite->room_index = result;

        if (actor->pending_turn_updates > 0) {
            if (actor->flags1C & ACTOR_PARALYZED) {
                update_actor_status_and_mp(actor);
                return;
            }

            if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
                choose_block_move_slot_a(body, position, sprite, actor);
                return;
            }

            if ((actor->action_flags & ACTOR_ACTION_PENDING) == 0) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                        return;
                    }
                }

                if (relink_hikewne_path(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->action_flags |= ACTOR_ACTION_AUTOMATIC;
                if ((actor->action_flags & ACTOR_ACTION_PENDING) == 0) {
                    choose_block_move_slot_a(body, position, sprite, actor);
                    return;
                }
            }

            action_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
            case TURN_ACTION_SPECIAL:
                body->action_state_flags |= 0x8000;
                                        /* fallthrough */
            case TURN_ACTION_ATTACK:
                if ((actor->flags1C & ACTOR_PLAYER_SIDE) &&
                    ((actor->action_flags & ACTOR_ACTION_CODE_MASK) == TURN_ACTION_ATTACK)) {
                    body->action_state_flags &= 0x7FFF;
                }
                if (try_dreamin_attack(body, position, sprite, actor) != 0) {
                    return;
                }
                begin_dreamin_attack(body, position, sprite, actor);
                return;

            case TURN_ACTION_COMBINED_1:
            case TURN_ACTION_COMBINED_2:
            case TURN_ACTION_COMBINED_3:
                result = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
                player = primary_actor_record;
                actor->facing = result;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(body, position, sprite, dreamin_spell_direction_frames, dreamin_action_continuation_address);
                    return;
                }
                                        /* fallthrough */
            case TURN_ACTION_WAIT:
                update_actor_status_and_mp(actor);
                return;

            case TURN_ACTION_ABILITY_1:
            case TURN_ACTION_ABILITY_2:
            case TURN_ACTION_ABILITY_3:
                begin_actor_spell_action(body, position, sprite, dreamin_spell_direction_frames, dreamin_action_continuation_address);
                return;

            case TURN_ACTION_UNUSED:
            case TURN_ACTION_SPECIAL_2:
            case TURN_ACTION_MOVE:
            default:
                choose_block_move_slot_a(body, position, sprite, actor);
                return;
            }
        }

        flags = actor->flags1C;
        if ((flags & ACTOR_PLAYER_SIDE) == 0) {
            entry_index = (s8)result;
            if (entry_index >= 0) {
                entry_base = dungeon_rooms;
                entry = &entry_base[entry_index];
            }
            if (entry_index < 0 ||
                !(entry->flags & ROOM_HOLY_BEAM)) {
                if ((flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) == 0) {
                    if (test_neighbor_position_relation(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                        result = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
                        actor->facing = result;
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
    }
    if (sprite->frameTable != dreamin_direction_frames) {
        sprite->frameTable = dreamin_direction_frames;
        select_sprite_entry(
            sprite,
            dreamin_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
    }
}

