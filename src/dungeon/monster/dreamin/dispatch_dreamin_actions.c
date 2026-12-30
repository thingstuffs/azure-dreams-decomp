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
#include "dungeon/monster/dragon/transition_effect.h"

/* Selects Dreamin's movement, attacks, hypnosis (TURN_ACTION_SPECIAL) and spells, and restores its idle frames. */
void update_dreamin_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    DungeonGlobalStatus *dungeon_status;
    s32 initial_actor_flags;
    s32 actor_flags;
    s32 room_result;
    s32 facing_angle;
    s32 action_kind;
    s32 room_index;
    DungeonRoom *rooms;
    DungeonRoom *room;
    ActorRecord *player;
    u16 facing_flags;

    dungeon_status = &g_dungeon_status;
    if (dungeon_status->flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
    } else {
        initial_actor_flags = actor->creature.state_flags;
        actor->creature.state_flags = initial_actor_flags & ~ACTOR_ASLEEP;

        if ((dungeon_status->flags & TURN_ACTORS_CHOOSE) == 0) {
            if (initial_actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (body->action_id != ACTOR_STATE_NO_OP) {
                if (sprite->frameTable != dreamin_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, dreamin_direction_frames, actor->creature.facing);
                }
                body->action_id = ACTOR_STATE_NO_OP;
            }

            body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, sprite, dreamin_hurt_direction_frames) != 0) {
                    return;
                }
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

        room_result = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        sprite->room_index = room_result;

        if (actor->creature.pending_turn_updates > 0) {
            if (actor->creature.state_flags & ACTOR_PARALYZED) {
                update_actor_status_and_mp(actor);
                return;
            }

            if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
                choose_monster_move(body, position, sprite, actor);
                return;
            }

            if ((actor->creature.action_flags & ACTOR_ACTION_PENDING) == 0) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    if (move_actor_after_in_turn_order(
                            actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }

                if (resolve_monster_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
                if ((actor->creature.action_flags & ACTOR_ACTION_PENDING) == 0) {
                    choose_monster_move(body, position, sprite, actor);
                    return;
                }
            }

            action_kind = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_kind) {
            case TURN_ACTION_SPECIAL:
                body->action_state_flags |= DREAMIN_HYPNOSIS_CHOSEN;
                                        /* fallthrough */
            case TURN_ACTION_ATTACK:
                if ((actor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
                    ((actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) == TURN_ACTION_ATTACK)) {
                    body->action_state_flags &= ~DREAMIN_HYPNOSIS_CHOSEN;
                }
                if (try_dreamin_attack(body, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
                    return;
                }
                begin_dreamin_attack(body, position, sprite, actor);
                return;

            case TURN_ACTION_COMBINED_1:
            case TURN_ACTION_COMBINED_2:
            case TURN_ACTION_COMBINED_3:
                facing_angle = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
                player = primary_actor_record;
                actor->creature.facing = facing_angle;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(body, position, sprite, dreamin_spell_direction_frames,
                                             update_dreamin_turn);
                    return;
                }
                                        /* fallthrough */
            case TURN_ACTION_WAIT:
                update_actor_status_and_mp(actor);
                return;

            case TURN_ACTION_ABILITY_1:
            case TURN_ACTION_ABILITY_2:
            case TURN_ACTION_ABILITY_3:
                begin_actor_spell_action(body, position, sprite, dreamin_spell_direction_frames, update_dreamin_turn);
                return;

            case TURN_ACTION_UNUSED:
            case TURN_ACTION_SPECIAL_2:
            case TURN_ACTION_MOVE:
            default:
                choose_monster_move(body, position, sprite, actor);
                return;
            }
        }

        actor_flags = actor->creature.state_flags;
        if ((actor_flags & ACTOR_PLAYER_SIDE) == 0) {
            room_index = (s8)room_result;
            if (room_index >= 0) {
                rooms = dungeon_rooms;
                room = &rooms[room_index];
            }
            if (room_index < 0 ||
                !(room->flags & ROOM_HOLY_BEAM)) {
                if ((actor_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) == 0) {
                    if (are_tiles_adjacent_no_cross_room_diagonal(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                        facing_angle = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
                        actor->creature.facing = facing_angle;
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
        SELECT_VIEW_FRAMES(sprite, dreamin_direction_frames, actor->creature.facing);
    }
}
