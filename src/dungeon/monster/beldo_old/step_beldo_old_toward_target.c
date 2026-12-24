#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/actor_status.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/stale_bank_imports.h"
#include "dungeon/globals.h"
#include "dungeon/monster/beldo_old.h"
#include "engine/scene/cd_state.h"
#include "dungeon/level/terrain_surface_height_api.h"

extern s32 return_zero_fn(void *, void *, void *, void *);
extern void find_active_rect_containing_point(void *, s8, void *, void *); /* Unprototyped: stale-bank call (include/dungeon/stale_bank_imports.h); its callee at this address is not shown to be this function */

extern u8 free_node_list_head[];

/* Updates an actor's movement direction, position, and remaining path steps. */
void step_beldo_old_toward_target(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    DungeonGlobalStatus *dungeon_state = &beldo_old_dungeon_status;
    u16 dungeon_flags = dungeon_state->flags;
    s32 limit_detour = 0;
    s16 detour_test;
    s32 actor_flags;
    s32 trial_angle;
    s32 facing_or_flags;
    u16 turn_flags;
    s16 turn_index;
    s32 step_offset;
    ActorRecord *blocker;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor->movement_queue_state >= 0) {
        if (actor->ai_mode >= 2 ||
            (s16)return_zero_fn(body, position, sprite, actor) == 0) {
            func_800A86C4(actor);
            return;
        }
        if (dungeon_state->active_actor == actor) {
            actor->action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    func_800A06B4(sprite, actor, 3, 6, &body->route_room);
    actor_flags = actor->flags1C;
    if (actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
        if (actor_flags & ACTOR_CONFUSED) {
            blocker = func_8009F09C(actor, sprite->tile_x,
                                  sprite->tile_y);
            if (blocker != 0) {
                SpriteFrameState *blocker_sprite = NODE_HEADER(blocker)->sprite;
                s16 target_angle = func_8009F608(
                    sprite->tile_x, sprite->tile_y,
                    blocker_sprite->tile_x,
                    blocker_sprite->tile_y,
                    &body->action_state_flags);
                actor->facing = target_angle;
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor->flags14 & ACTOR_CONFUSION_ROLLED)) {
                actor->flags14 |= ACTOR_CONFUSION_ROLLED;
                actor->facing +=
                    (func_800A59E8() & 7) << 9;
            }
        } else {
            if (func_8009F2E0(actor, sprite->tile_x,
                              sprite->tile_y,
                              actor->facing) != 0) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                u8 *target_position;
                s32 direction_offset;
                s16 target_angle;
                s32 target_x;
                s32 target_y;
                u16 *turn_state;
                target_position = free_node_list_head;
                direction_offset =
                    ((actor->approach_direction + (beldo_old_target_actor->facing >> 9)) & 7) << 1;
                target_x = target_position[0x24] + (u16)beldo_old_direction_tile_x_steps[direction_offset >> 1];
                target_y = target_position[0x25] + (u16)beldo_old_direction_tile_y_steps[direction_offset >> 1];

                if (sprite->tile_x == (u16)target_x &&
                    sprite->tile_y == (u16)target_y) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                turn_state = &body->action_state_flags;
                target_angle = func_8009F608(
                    sprite->tile_x, sprite->tile_y,
                    (s16)target_x, (s16)target_y, turn_state);
                actor->facing = target_angle;
                if (func_800996B0(target_angle, sprite, actor, 0x20) <= 0) {
                    actor->facing = func_8009F608(
                        sprite->tile_x, sprite->tile_y,
                        free_node_list_head[0x24], free_node_list_head[0x25], turn_state);
                }
                if (func_8009EB6C(
                        sprite->tile_x, sprite->tile_y,
                        free_node_list_head[0x24], free_node_list_head[0x25]) != 0) {
                    limit_detour = 1;
                }
            } else {
                find_active_rect_containing_point(sprite, body->route_room, actor,
                              &body->action_state_flags);
            }
        }
    } else if (sprite->room_index >= 0 &&
               beldo_old_dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM) {
        find_active_rect_containing_point(sprite, body->route_room, actor,
                      &body->action_state_flags);
    } else if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
        blocker = func_8009F2E0(actor, sprite->tile_x,
                              sprite->tile_y,
                              actor->facing);
        if (blocker != 0 &&
            (blocker->flags1C & ACTOR_PLAYER_SIDE) &&
            func_8009EF24(blocker, actor) < 0x81) {
            if (func_80099330(
                    (actor->facing >> 9) & 0xFFFF,
                    sprite->tile_x, sprite->tile_y,
                    actor->ground_height - 0x20) != 0) {
                actor->movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }

        if (actor->flags1C & ACTOR_PLAYER_AWARE) {
            u8 *target_position = free_node_list_head;
            actor->facing = func_8009F608(
                sprite->tile_x, sprite->tile_y,
                target_position[0x24], target_position[0x25], &body->action_state_flags);
            if (func_8009EB6C(
                    sprite->tile_x, sprite->tile_y,
                    target_position[0x24], target_position[0x25]) != 0) {
                if (func_8009EF24(beldo_old_target_actor, actor) < 0x81) {
                    if (func_80099330(
                            (actor->facing >> 9) & 0xFFFF,
                            sprite->tile_x,
                                sprite->tile_y,
                            actor->ground_height - 0x20) != 0) {
                        actor->movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
            }
        } else {
            find_active_rect_containing_point(sprite, body->route_room, actor,
                          &body->action_state_flags);
        }
    }

    turn_index = -1;

    while (++turn_index < 8) {
        turn_flags = body->action_state_flags;
        facing_or_flags = actor->facing;
        if (turn_flags & ACTION_FACING_ROUNDED_UP) {
            trial_angle = facing_or_flags - beldo_turn_angle_steps[turn_index];
        } else {
            trial_angle = facing_or_flags + beldo_turn_angle_steps[turn_index];
        }

        if (func_800996B0(trial_angle, sprite, actor, 0x20) > 0) {
            s16 *x_step;

            if (turn_index >= 3) {
                detour_test = limit_detour;
                if (detour_test != 0) {
                    actor->movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }

            actor->facing = trial_angle;
            actor->path_x[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->path_y[actor->movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->movement_queue_state++;

            func_800991C0(
                sprite->tile_x, sprite->tile_y,
                (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            x_step = beldo_old_direction_tile_x_steps;
            step_offset = (actor->facing >> 8) & 0xE;
            x_step += step_offset >> 1;
            sprite->tile_x += *x_step;
            sprite->tile_y += beldo_old_direction_tile_y_steps[step_offset >> 1];

            func_8009900C(
                sprite->tile_x, sprite->tile_y,
                (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            break;
        }

        if (turn_index == 0 &&
            *(u16 *)&cd_queue_buffered_argument_word_1 != SPRITE_TILE_PAIR(sprite)) {
            if (func_80098F70(actor,
                    NODE_BODY(beldo_old_target_actor->previous_actor_header)) != 0) {
                return;
            }
        }

    }

    if (turn_index >= 8) {
        s32 progress = actor->movement_queue_state;
        progress &= PATH_LENGTH_MASK;
        actor->movement_queue_state = progress;
        facing_or_flags = actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->action_flags = facing_or_flags;
        func_800A86C4(actor);
        return;
    }

    actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->pending_turn_updates--;
    beldo_old_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor->pending_turn_updates == 0) {
        actor->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    turn_index = func_800BB784(
        tile_origin(sprite->tile_x) | 0x20,
        tile_origin(sprite->tile_y) | 0x20,
        actor->ground_height - 0x20);
    if (turn_index < 0x200) {
        actor->ground_height = turn_index;
    }
}
