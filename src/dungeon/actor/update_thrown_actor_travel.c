#include "dungeon/actor/tile_overlap_recovery.h"
#include "dungeon/effect/screen.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/actor.h"
#include "dungeon/item/state.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/awareness.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Advance tile movement, handle object contact, and finalize the stopping position. */
s32 update_thrown_actor_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 resolved_x;
    u16 resolved_y;
    s32 contact_tile_mask;
    s32 stop_tile_mask;
    s32 contact_flags;
    s32 stop_flags;
    u8 contact_x;
    u8 contact_y;
    u8 stop_x;
    u8 stop_y;
    s16 move_ticks;
    s16 ground_height;
    ActorRecord *hit_object;

    move_ticks = body->action_timer;
    if (move_ticks != 0) {
        position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / move_ticks;
        position->velocity_y.v = (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
    }
    body->action_timer--;
    if (body->action_timer <= 0) {
        hit_object = prepare_directional_attack(actor, sprite, actor->creature.movement_facing, ATTACK_OWN_TILE, NULL);
        if (hit_object != NULL) {
            apply_attack_power_and_element_effects(actor, 4, 1, HIT_NOT_REFLECTED,
                                                   actor->creature.movement_facing + ANGLE_HALF_TURN, NULL, 1);
            apply_attack_power_and_element_effects(hit_object, 8, 1, HIT_NOT_REFLECTED, actor->creature.movement_facing,
                                                   NULL, 1);
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
            body->route_room = sprite->room_index;
            sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
            update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
            if (find_valid_nearby_position(actor, sprite->tile_x, sprite->tile_y, &resolved_x, &resolved_y) == 0) {
                set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
                begin_actor_random_warp(body, position, sprite, actor);
                return 0;
            } else {
                sprite->tile_x = resolved_x;
                sprite->tile_y = resolved_y;
                set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
                contact_flags = actor->creature.state_flags;
                contact_x = sprite->tile_x;
                contact_y = sprite->tile_y;
                contact_tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
                if (contact_flags & ACTOR_PLAYER_SIDE) {
                    contact_tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
                }
                set_tile_flags_or_count_occupant(contact_x, contact_y, contact_tile_mask);
                actor->creature.state_flags &= ~ACTOR_THROW_ACTIVE;
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                body->action_timer = 0;
                actor->creature.movement_queue_state = 0;
                return 1;
            }
        }
        if (check_neighbor_tile_blocking(actor->creature.movement_facing, position, sprite) != 0 &&
            --actor->creature.action_param > 0) {
            sprite->tile_x += dir_step_x[actor->creature.movement_facing >> DIRECTION_SHIFT & DIRECTION_MASK];
            sprite->tile_y += dir_step_y[actor->creature.movement_facing >> DIRECTION_SHIFT & DIRECTION_MASK];
            body->action_timer = 2;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            body->route_room = sprite->room_index;
            sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
            update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &body->route_room);
            ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                          tile_center(sprite->tile_y),
                                                          position->z.w.i - HEIGHT_STEP);
            if (ground_height < TERRAIN_NO_FLOOR) {
                body->height_offset.w.i = 0;
                actor->creature.ground_height = ground_height;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            body->action_timer = 0;
            actor->creature.state_flags = (actor->creature.state_flags | ACTOR_REFRESH_GROUND) & ~ACTOR_THROW_ACTIVE;
            if (find_valid_nearby_position(actor, sprite->tile_x, sprite->tile_y, &resolved_x, &resolved_y) == 0) {
                set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
                begin_actor_random_warp(body, position, sprite, actor);
                return 0;
            } else {
                sprite->tile_x = resolved_x;
                sprite->tile_y = resolved_y;
                set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
                stop_flags = actor->creature.state_flags;
                stop_x = sprite->tile_x;
                stop_y = sprite->tile_y;
                stop_tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
                if (stop_flags & ACTOR_PLAYER_SIDE) {
                    stop_tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
                }
                set_tile_flags_or_count_occupant(stop_x, stop_y, stop_tile_mask);
                actor->creature.movement_queue_state = 0;
                return 1;
            }
        }
    }
    return 0;
}
