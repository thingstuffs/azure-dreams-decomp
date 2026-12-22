#include "dungeon/actor/lifecycle.h"
#include "dungeon/level/room_flags.h"
#include "shared/sprite_frame_state.h"
/* Checks adjacent tiles, advances routes, and selects eligible targets. */
#include "dungeon/actor/action_target_selection_g00359.h"
#include "dungeon/actor.h"
#include "shared/tile_object.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
#include "dungeon/item/actor_target.h"
#include "shared/dungeon_height_query.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state.h"

/* Checks whether a directional step is in bounds and clear of obstacles. */
s32 check_adjacent_step_clear(u32 action_flags, SpriteFrameState *sprite, ActorRecord *object, u16 height_offset) {
    u16 tile_flags;
    s16 direction;
    u16 target_x;
    u16 target_y;
    u32 world_x;
    u32 world_y;
    MapGrid *map;
    u16 height;
    s16 room;

    direction = (action_flags >> 9) & 7;
    target_x = sprite->tile_x + dir_step_x[direction];
    map = &g_game_work.map;
    if (target_x == 0 || ((1 << map->shiftX) - 1) < target_x) {
        return -1;
    }
    target_y = sprite->tile_y + dir_step_y[direction];
    if (target_y == 0 || ((1 << map->shiftY) - 1) < target_y) {
        return -1;
    }
    world_x = sprite->tile_x << 6;
    world_y = sprite->tile_y << 6;
    target_x = world_x + 0x20;
    height = object->ground_height;
    target_y = world_y + 0x20;
    if ((check_diagonal_side_height((u16)direction, target_x >> 6, target_y >> 6, height - height_offset) << 16) == 0) {
        return 0;
    }
    target_x = direction_x_offsets[direction] + target_x;
    target_y = direction_y_offsets[direction] + target_y;
    get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y, direction, &tile_flags);
    if (tile_flags & 0x8002) {
        return 0;
    }
    if (sprite->room_index < 0) {
        room = find_active_rect_containing_point((sprite->tile_x + (u16)dir_step_x[direction]) & 0xFFFF, (sprite->tile_y + (u16)dir_step_y[direction]) & 0xFFFF);
        if (room >= 0 && (dungeon_rooms[room].flags & ROOM_HOLY_BEAM) && !(object->flags1C & ACTOR_PLAYER_SIDE)) {
            return 0;
        }
    }
    if ((s16)sample_terrain_surface_height(target_x, target_y, (s16)(height - height_offset)) >= 0x201) {
        return -1;
    }
    return 1;
}

/* Find a movement direction, record the tile, and update the actor's position and height. */
void step_actor_along_route(ActorRecord *body, s32 unused, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 next_heading;
    s16 height;
    s16 scan_result;
    s32 heading;
    s32 heading_offset;
    s16 *heading_offsets;
    SpriteFrameState *map_state;
    s32 direction_index;
    s8 tile_type;

    if (g_dungeon_status.flags & 0x4000) {
        update_actor_status_and_mp(actor);
        return;
    }
    if (!(g_dungeon_status.flags & 0x2000)) {
        return;
    }
    update_actor_proximity_flag(sprite, actor, 3, 6, &body->route_room);
    tile_type = sprite->room_index;
    if (tile_type >= 0 && (dungeon_rooms[tile_type].flags & ROOM_HOLY_BEAM)) {
        select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
    } else if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
        select_actor_route_target(sprite, body->route_room, actor, &body->action_state_flags);
    }
    scan_result = 0;
    heading_offsets = actor_turn_angle_offsets;
    map_state = &reference_tile_object;
    for (; scan_result < 8; scan_result++) {
        heading = actor->facing;
        if (body->action_state_flags & 2) {
            heading_offset = heading_offsets[scan_result];
            next_heading = heading - heading_offset;
        } else {
            heading_offset = heading_offsets[scan_result];
            next_heading = heading + heading_offset;
        }
        if ((check_adjacent_step_clear(next_heading, sprite, actor, 0x20) << 0x10) > 0) {
            actor->facing = next_heading;
            actor->path_x[actor->movement_queue_state & 0x7F] = sprite->tile_x;
            actor->path_y[actor->movement_queue_state & 0x7F] = sprite->tile_y;
            actor->movement_queue_state++;
            direction_index = (actor->facing >> 9) & 7;
            sprite->tile_x += dir_step_x[direction_index];
            sprite->tile_y += dir_step_y[direction_index];
            break;
        }
        if (scan_result == 0 && SPRITE_TILE_PAIR(map_state) != SPRITE_TILE_PAIR(sprite)) {
            if ((check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) << 0x10) != 0) {
                return;
            }
        }
    }

    if (scan_result >= 8) {
        actor->movement_queue_state = actor->movement_queue_state & 0x7F;
        actor->action_flags = (u16) (actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
        update_actor_status_and_mp(actor);
        return;
    }
    actor->action_flags = (u16) (actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
    body->route_room = (s8) (u8) sprite->room_index;
    actor->pending_turn_updates = actor->pending_turn_updates - 1;
    g_dungeon_status.activity_counts.parts.pending_movement_count = (u16) (((u16)g_dungeon_status.activity_counts.parts.pending_movement_count) + 1);
    if (actor->pending_turn_updates == 0) {
        actor->movement_queue_state = actor->movement_queue_state & 0x7F;
        return;
    }
    scan_result = (s16)sample_terrain_surface_height((sprite->tile_x << 6) | 0x20, (sprite->tile_y << 6) | 0x20,
        (s16) (actor->ground_height - 0x20));
    height = scan_result;
    if (height < 0x200) {
        actor->ground_height = scan_result;
    }
}

/* Attempt an action toward the target and decrement the actor counter on success. */
s32 try_attack_target_tile(ActorRecord *object_ptr, void *action_context, SpriteFrameState *target_ptr, ActorRecord *actor_ptr)
{
    s32 action_mode;
    ActorRecord *target_actor;
    s32 clear_action_flag;
    ActorRecord *object;
    ActorRecord *actor;
    ObjectPosition *context;
    SpriteFrameState *target;
    u16 global_flags;

    object = object_ptr;
    actor = actor_ptr;
    actor->movement_queue_state &= 0x7F;
    context = action_context;
    if (!(g_dungeon_status.flags & 0x2000)) {
        target = target_ptr;

        actor->flags14 |= ACTOR_CLASS_ENABLED;
        actor->flags1C |= ACTOR_PLAYER_SIDE;
        target_actor = find_eligible_entry_at_coordinates(actor, target->tile_x, target->tile_y);
        clear_action_flag = ~0x2000;
        actor->flags14 &= clear_action_flag;
        actor->flags1C &= clear_action_flag;
        global_flags = g_dungeon_status.flags;
        if (!(global_flags & 0x2000)) {
            goto check_flag_8;
        }
    }
fail:
    return -1;
check_flag_8:
    if (global_flags & 8) {
        goto fail;
    }

    if ((u16)(-get_actor_height_difference(target_actor, actor) + 0x40) >= 0x81U) {
        return 0;
    }
    if ((try_claim_dungeon_action_slot(actor) << 16) != 0) {
        goto fail;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), context, 8, 0x300);
    if ((try_claim_dungeon_action_slot(actor) << 16) != 0) {
        goto fail;
    }

    object->action_phase = 0;
    object->unk_8C.handler = 0;
    object->action_id = 0x11;
    actor->accuracy = 0x80;
    action_mode = 0;
    actor->attack_bonus = 0;
    actor->flags14 |= ACTOR_CLASS_ENABLED;
    actor->flags1C |= ACTOR_PLAYER_SIDE;
    prepare_directional_attack(actor, target, actor->facing, action_mode, 0);
    actor->flags14 &= clear_action_flag;
    actor->flags1C &= clear_action_flag;
    actor->pending_turn_updates--;
    return 1;
}

/* Selects a target and updates the object's state before dispatching its action. */
s32 choose_best_eligible_entry_for_actor(ActorRecord *actor_arg, s32 action_arg, SpriteFrameState *origin) {
    ActorRecord *actor;
    s32 clear_flag_mask;
    SpriteFrameState *target;
    ActorRecord *found_entry;
    ActorRecord *target_entry;

    actor = actor_arg;
    actor->flags14 |= ACTOR_CLASS_ENABLED;
    actor->flags1C |= ACTOR_PLAYER_SIDE;
    actor->target = choose_best_eligible_entry(origin, actor, 4);

    clear_flag_mask = -0x2001;
    actor->flags14 &= clear_flag_mask;
    target_entry = actor->target;
    actor->flags1C &= clear_flag_mask;
    if (target_entry != 0) {
        target = NODE_HEADER(target_entry)->sprite;
        actor->flags14 |= ACTOR_CLASS_ENABLED;
        actor->flags1C |= ACTOR_PLAYER_SIDE;
        found_entry = find_eligible_entry_at_coordinates(
            actor,
            origin->tile_x,
            origin->tile_y);
        actor->flags14 &= clear_flag_mask;
        actor->flags1C &= clear_flag_mask;
        if (found_entry == actor->target) {
            try_attack_target_tile(actor, action_arg, origin, actor);
            return 0;
        }
        actor->facing = get_rounded_facing_and_rounding_flag(
            origin->tile_x,
            origin->tile_y,
            target->tile_x,
            target->tile_y,
            &actor->action_state_flags);
        actor->action_flags |= ACTOR_ACTION_PENDING;
    }

    step_actor_along_route(actor_arg, action_arg, origin, actor);
    return 0;
}
