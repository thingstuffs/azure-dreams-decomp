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
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo_old.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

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
    s32 direction;
    ActorRecord *blocker;

    if ((dungeon_flags & TURN_ACTORS_DONE) || (s8)actor->creature.movement_queue_state >= 0) {
        if (actor->creature.ai_mode >= FAMILIAR_SUPPORTS ||
            return_zero_beldo_hook(body, position, sprite, actor) == 0) {
            func_800A86C4(actor);
            return;
        }
        if (dungeon_state->active_actor == actor) {
            actor->creature.action_flags = ACTOR_ACTION_PENDING | ACTOR_ACTION_AUTOMATIC | TURN_ACTION_ATTACK;
        }
        return;
    }
    if (!(dungeon_flags & TURN_ACTORS_CHOOSE)) {
        return;
    }

    func_800A06B4(sprite, actor, 3, 6, &body->route_room);
    actor_flags = actor->creature.state_flags;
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
                actor->creature.facing = target_angle;
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
            if (!(actor->creature.property_flags & ACTOR_CONFUSION_ROLLED)) {
                actor->creature.property_flags |= ACTOR_CONFUSION_ROLLED;
                actor->creature.facing +=
                    (func_800A59E8() & 7) << 9;
            }
        } else {
            if (func_8009F2E0(actor, sprite->tile_x,
                              sprite->tile_y,
                              actor->creature.facing) != 0) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }
    } else if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                s32 direction_offset;
                s16 target_angle;
                s32 target_x;
                s32 target_y;
                u16 *turn_state;
                direction_offset =
                    ((actor->creature.approach_direction + (beldo_old_target_actor->creature.facing >> DIRECTION_SHIFT)) & DIRECTION_MASK) << 1;
                target_x = beldo_old_reference_tile_object.tile_x + (u16)beldo_old_direction_tile_x_steps[direction_offset >> 1];
                target_y = beldo_old_reference_tile_object.tile_y + (u16)beldo_old_direction_tile_y_steps[direction_offset >> 1];

                if (sprite->tile_x == (u16)target_x &&
                    sprite->tile_y == (u16)target_y) {
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }

                turn_state = &body->action_state_flags;
                target_angle = func_8009F608(
                    sprite->tile_x, sprite->tile_y,
                    (s16)target_x, (s16)target_y, turn_state);
                actor->creature.facing = target_angle;
                if (func_800996B0(target_angle, sprite, actor, 0x20) <= 0) {
                    actor->creature.facing = func_8009F608(
                        sprite->tile_x, sprite->tile_y,
                        beldo_old_reference_tile_object.tile_x, beldo_old_reference_tile_object.tile_y, turn_state);
                }
                if (func_8009EB6C(
                        sprite->tile_x, sprite->tile_y,
                        beldo_old_reference_tile_object.tile_x, beldo_old_reference_tile_object.tile_y) != 0) {
                    limit_detour = 1;
                }
            } else {
                func_8009FB34(sprite, body->route_room, actor, &body->action_state_flags);
            }
        }
    } else if (sprite->room_index >= 0 &&
               beldo_old_dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM) {
        func_8009FB34(sprite, body->route_room, actor, &body->action_state_flags);
    } else if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
        blocker = func_8009F2E0(actor, sprite->tile_x,
                              sprite->tile_y,
                              actor->creature.facing);
        if (blocker != 0 &&
            (blocker->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            func_8009EF24(blocker, actor) < 0x81) {
            if (func_80099330(
                    (actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
                    sprite->tile_x, sprite->tile_y,
                    actor->creature.ground_height - 0x20) != 0) {
                actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
            SpriteFrameState *target_position = &beldo_old_reference_tile_object;
            actor->creature.facing = func_8009F608(
                sprite->tile_x, sprite->tile_y,
                target_position->tile_x, target_position->tile_y, &body->action_state_flags);
            if (func_8009EB6C(
                    sprite->tile_x, sprite->tile_y,
                    target_position->tile_x, target_position->tile_y) != 0) {
                if (func_8009EF24(beldo_old_target_actor, actor) < 0x81) {
                    if (func_80099330(
                            (actor->creature.facing >> DIRECTION_SHIFT) & 0xFFFF,
                            sprite->tile_x,
                                sprite->tile_y,
                            actor->creature.ground_height - 0x20) != 0) {
                        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                        return;
                    }
                }
            }
        } else {
            func_8009FB34(sprite, body->route_room, actor, &body->action_state_flags);
        }
    }

    turn_index = -1;

    while (++turn_index < DIRECTION_COUNT) {
        turn_flags = body->action_state_flags;
        facing_or_flags = actor->creature.facing;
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
                    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
                    return;
                }
            }

            actor->creature.facing = trial_angle;
            actor->creature.path_x[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_x;
            actor->creature.path_y[actor->creature.movement_queue_state & PATH_LENGTH_MASK] =
                sprite->tile_y;
            actor->creature.movement_queue_state++;

            func_800991C0(
                sprite->tile_x, sprite->tile_y,
                (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            x_step = beldo_old_direction_tile_x_steps;
            direction = FACING_DIRECTION(actor->creature.facing);
            x_step += direction;
            sprite->tile_x += *x_step;
            sprite->tile_y += beldo_old_direction_tile_y_steps[direction];

            func_8009900C(
                sprite->tile_x, sprite->tile_y,
                (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            break;
        }

        if (turn_index == 0 &&
            (beldo_old_reference_tile_object.tile_x != sprite->tile_x ||
                beldo_old_reference_tile_object.tile_y != sprite->tile_y)) {
            if (func_80098F70(actor,
                    NODE_BODY(beldo_old_target_actor->creature.previous_actor_header)) != 0) {
                return;
            }
        }

    }

    if (turn_index >= DIRECTION_COUNT) {
        s32 progress = actor->creature.movement_queue_state;
        progress &= PATH_LENGTH_MASK;
        actor->creature.movement_queue_state = progress;
        facing_or_flags = actor->creature.action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
        actor->creature.action_flags = facing_or_flags;
        func_800A86C4(actor);
        return;
    }

    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    body->route_room = sprite->room_index;
    actor->creature.pending_turn_updates--;
    beldo_old_dungeon_status.activity_counts.parts.pending_movement_count++;
    if (actor->creature.pending_turn_updates == 0) {
        actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    turn_index = func_800BB784(
        tile_origin(sprite->tile_x) | TILE_SIZE / 2,
        tile_origin(sprite->tile_y) | TILE_SIZE / 2,
        actor->creature.ground_height - 0x20);
    if (turn_index < 0x200) {
        actor->creature.ground_height = turn_index;
    }
}
