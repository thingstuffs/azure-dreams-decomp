#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "dungeon/level/room_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/item_ids.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/level.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

struct ObjectNodeHeader;
#include "dungeon/level/tile.h"
#include "shared/object_node.h"
#include "dungeon/level/outer_ring.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "engine/entity.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/system.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "modules/dungeon_engine_tile_map_fragment_b48c8.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "modules/dungeon_engine_tile_map_abi_views.h"
#include "dungeon/level/check_diagonal_side_height.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
#include "dungeon/player/held_item_kind_data.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/monster_ids.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/item/position.h"
#include "dungeon/level/generation_cell.h"

/* Fractional bits removed from turn_speed times turn_scale in tile.c. */
#define TURN_SCALE_FRACTION_BITS 8 /* Convert the scaled speed to a turn gain for both prediction and accumulation */

/* Give the actor its turn gain (turn_speed scaled by turn_scale), reopen its path choice and clear its once-per-turn
 * flags and pending experience. */
void advance_actor_turn_fraction(ActorRecord *entity) {
    entity->creature.movement_queue_state = PATH_CHOICE_OPEN;
    *(u16 *)&entity->creature.turn_fraction +=
        (entity->creature.turn_speed * g_dungeon_status.turn_scale) >> TURN_SCALE_FRACTION_BITS;
    entity->creature.pending_experience_low = 0;
    entity->creature.pending_experience_high = 0;
    entity->creature.state_flags &= ~ACTOR_TURN_ORDER_DONE;
    entity->creature.property_flags &= ~(ACTOR_CONFUSION_ROLLED | ACTOR_ABILITY_ROLLED | ACTOR_ONCE_PER_TURN_DONE);
}

/* Give the turn gain to each actor that is not a party member, walking from first_node until the player is reached. */
void advance_non_party_turn_fractions(ObjectNodeHeader *first_node) {
    ActorRecord *entry;

    entry = NODE_BODY(first_node);
    if (entry != primary_actor_record) {
        do {
            if (!(entry->creature.property_flags & ACTOR_PARTY_MEMBER)) {
                advance_actor_turn_fraction(entry);
            }
            entry = NODE_BODY(entry->creature.next_actor_header);
        } while (entry != primary_actor_record);
    }
}

// Give the turn gain to each party member, walking from first_node until the player is reached.
void advance_party_turn_fractions(ObjectNodeHeader *first_node) {
    ActorRecord *entry;

    entry = NODE_BODY(first_node);
    if (entry != primary_actor_record) {
        do {
            if (entry->creature.property_flags & ACTOR_PARTY_MEMBER) {
                advance_actor_turn_fraction(entry);
            }
            entry = NODE_BODY(entry->creature.next_actor_header);
        } while (entry != primary_actor_record);
    }
}

/* Clears NODE_CALLBACK_RUNS and links the actor into the actor ring just before the player. */
void insert_node_before_primary_actor(ObjectNodeHeader *node) {
    ActorRecord *entry_links;
    ActorRecord *neighbor_links;
    ActorRecord *player;

    player = primary_actor_record;
    *(u32 *)&node->update_callback &= ~NODE_CALLBACK_RUNS;
    neighbor_links = NODE_BODY(player->creature.previous_actor_header);
    entry_links = NODE_BODY(node);
    entry_links->creature.next_actor_header = neighbor_links->creature.next_actor_header;
    entry_links->creature.previous_actor_header = player->creature.previous_actor_header;
    player->creature.previous_actor_header = node;
    neighbor_links->creature.next_actor_header = node;
}

/* Unlink a node and advance the global cursor if it references that node. */
void unlink_entity_node(ActorRecord *actor) {
    ObjectNodeHeader *cursor = actor_update_node_cursor;
    ObjectNodeHeader *prev;
    ObjectNodeHeader *next;
    ActorRecord *prev_links;
    ActorRecord *next_links;

    if (cursor == NODE_HEADER(actor)) {
        actor_update_node_cursor = actor->creature.next_actor_header;
    }

    prev = actor->creature.previous_actor_header;
    next = actor->creature.next_actor_header;
    if (prev != NULL && next != NULL) {
        prev_links = NODE_BODY(prev);
        next_links = NODE_BODY(next);
        prev_links->creature.next_actor_header = next;
        next_links->creature.previous_actor_header = prev;
        actor->creature.next_actor_header = NULL;
        actor->creature.previous_actor_header = NULL;
    }
}

/* Take every actor outside the party out of the actor ring, marking it to be linked back later, and stop monsters
 * from appearing. */
void remove_non_party_actors(void) {
    ActorRecord *entry;
    ObjectNodeHeader *node;
    ActorRecord *next_entry;

    entry = &dungeon_player_actor->actor;
    do {
        node = entry->creature.next_actor_header;
        next_entry = NODE_BODY(node);
        if (!(entry->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            node = NODE_HEADER(entry);
            node->flags |= NODE_RELINK_ACTOR;
            unlink_entity_node(entry);
        }
        entry = next_entry;
    } while (entry != &dungeon_player_actor->actor);

    dungeon_floor_flags |= FLOOR_NO_SPAWNS;
}

/*
 * Links the active nodes with NODE_RELINK_ACTOR into the actor ring before the primary actor, then clears FLOOR_NO_SPAWNS
 * except on the floor of the first visit.
 */
void link_pending_actor_nodes(void) {
    ObjectNodeHeader *node = active_node_list_head;

    if (node != NULL) {
        do {
            if (node->flags & NODE_RELINK_ACTOR) {
                insert_node_before_primary_actor(node);
            }
            node = node->next;
        } while (node != NULL);
    }
    if (GAME_STATE->dungeon_mode_state != DUNGEON_MODE_FIRST_VISIT) {
        dungeon_floor_flags &= ~FLOOR_NO_SPAWNS;
    }
}

/* Marks the actor processed and moves it immediately after the anchor. Returns zero without moving it if already
 * processed or itself the anchor. */
s16 move_actor_after_in_turn_order(ActorRecord *entry, ActorRecord *anchor) {
    ObjectNodeHeader *next;
    ActorRecord *follower;

    if (entry == anchor) {
        anchor->creature.state_flags |= ACTOR_TURN_ORDER_DONE;
        return 0;
    }
    if (entry->creature.state_flags & ACTOR_TURN_ORDER_DONE) {
        return 0;
    }
    entry->creature.state_flags |= ACTOR_TURN_ORDER_DONE;
    unlink_entity_node(entry);
    next = anchor->creature.next_actor_header;
    entry->creature.next_actor_header = next;
    follower = NODE_BODY(next);
    entry->creature.previous_actor_header = follower->creature.previous_actor_header;
    follower->creature.previous_actor_header = NODE_HEADER(entry);
    anchor->creature.next_actor_header = NODE_HEADER(entry);
    return 1;
}

/* Masks selecting direct flag edits instead of occupant count changes in tile.c. */
enum TileFlagUpdateMask {
    /* Clear these flags directly, retaining the item bit while multiple items share a tile */
    TILE_DIRECT_CLEAR_MASK = 0x8832,
    TILE_DIRECT_SET_MASK = 0xC832, /* Set the supplied flags by OR when any of these bits is present */
};

/* Sets flags on a map cell; given an occupant count mask instead, raises that side's count by one, stopping at 3. */
void set_tile_flags_or_count_occupant(s16 x, s16 y, u16 update_mask) {
    GameWork *game_work = &g_game_work;
    DungeonGenerationCell *cells = game_work->map.cells;
    DungeonGenerationCell *cell;
    u16 cycled_flags;
    u16 new_flags;

    cell = &cells[x + (y << game_work->map.shiftX)];
    if (update_mask & TILE_DIRECT_SET_MASK) {
        new_flags = cell->flags | update_mask;
    } else {
        cycled_flags = ((cell->flags & update_mask) + (update_mask & TILE_OCCUPANT_COUNT_UNITS)) &
                       TILE_OCCUPANT_COUNT_MASK;
        cell->flags &= ~update_mask;
        if (cycled_flags == 0) {
            if (update_mask == TILE_PLAYER_SIDE_COUNT_MASK) {
                cycled_flags = TILE_PLAYER_SIDE_COUNT_MASK;
            } else {
                cycled_flags = TILE_OTHER_SIDE_COUNT_MASK;
            }
        }

        new_flags = cell->flags | cycled_flags;
    }
    cell->flags = new_flags;
}

static __inline__ DungeonGenerationCell *neighbor_cell(GameWork *work, s16 x, s16 y, s16 direction) {
    s32 next_x = x + dir_step_x[direction];
    s32 next_y = y + dir_step_y[direction];
    DungeonGenerationCell *cells = work->map.cells;
    return &cells[next_x + (next_y << work->map.shiftX)];
}

/* Checks whether the neighboring tile in the given direction blocks movement: its masked flags are set or its tile value is zero. */
s32 is_neighbor_tile_blocked(s16 origin_x, s16 origin_y, s32 direction) {
    s32 result;
    DungeonGenerationCell *tile;

    tile = neighbor_cell(&g_game_work, origin_x, origin_y, direction);
    result = tile->flags & TILE_NO_STEP_MASK;
    if (result != 0) {
        result = 1;
        return result;
    }
    result = tile->kind;
    if (result != CELL_KIND_EMPTY) {
        result = 0;
        return result;
    }
    result = 1;
    return result;
}

/* Returns the face index of the neighbor cell in the given direction and writes that cell's flags. */
s16 get_offset_map_cell_value_and_flags(s16 x, s16 y, s16 offset_index, u16 *flags) {
    s32 grid_x;
    s32 grid_y;
    s32 entry_index;
    GameWork *game_work;
    DungeonGenerationCell *cells;

    grid_x = x + dir_step_x[offset_index];
    game_work = &g_game_work;
    grid_y = y + dir_step_y[offset_index];
    entry_index = grid_x + (grid_y << game_work->map.shiftX);
    cells = game_work->map.cells;
    *flags = cells[entry_index].flags;
    return cells[entry_index].kind;
}

/* Clears flags on a map cell or lowers a side's occupant count, not below 0. The item flag stays while two or more
 * items lie on the tile. */
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 update_mask) {
    DungeonGenerationCell *cells;
    MapGrid *map;

    cells = g_game_work.map.cells;
    map = &g_game_work.map;
    if (update_mask & TILE_DIRECT_CLEAR_MASK) {
        if (update_mask & TILE_HAS_ITEM) {
            s16 cell_x = x;
            s16 cell_y = y;

            if (count_floor_items_at_tile(cell_x, cell_y) >= 2) {
                return;
            }
            cells[cell_x + (cell_y << map->shiftX)].flags &= ~update_mask;
        } else {
            cells[(s16)x + ((s16)y << map->shiftX)].flags &= ~update_mask;
        }
    } else {
        s32 cell_x = (s16)x;
        s32 cell_y = (s16)y;
        s32 i;
        u16 old_flags;
        s16 remainder;

        i = cell_x + (cell_y << map->shiftX);
        old_flags = cells[i].flags;
        remainder = (old_flags & update_mask) - (update_mask & TILE_OCCUPANT_COUNT_UNITS);
        cells[i].flags = old_flags & ~update_mask;
        if (remainder < 0) {
            remainder = 0;
        }
        cells[cell_x + (cell_y << map->shiftX)].flags |= remainder;
    }
}

/* Returns 0 if the direction is diagonal and one of its two side tiles has a map face but no floor found from the
 * height; else returns 1. */
s16 check_diagonal_side_height(u16 direction, s16 tile_x, s16 tile_y, s16 height) {
    s32 tile_flags;
    s32 side;
    u32 dir;
    u16 saved_dir;
    s16 h;
    s32 x;
    s32 y;

    saved_dir = direction;
    h = height;
    if (direction & DIRECTION_DIAGONAL_BIT) {
        x = tile_x;
        y = tile_y;
        for (side = -1; side < 2; side += 2) {
            if (get_offset_map_cell_value_and_flags(x, y, (saved_dir + side) & DIRECTION_MASK,
                                                    &tile_flags) != CELL_KIND_EMPTY) {
                dir = (saved_dir + side) & DIRECTION_MASK;
                if (sample_terrain_surface_height(tile_center(x) + direction_x_offsets[dir],
                                                  tile_center(y) + direction_y_offsets[dir], h) > TERRAIN_NO_FLOOR) {
                    break;
                }
            }
        }
        if (side < 2) {
            return 0;
        }
    }
    return 1;
}

/* Checks movement clearance and classifies the destination height relative to the actor. */
s16 check_movement_clearance_and_height(s16 move_angle, SpriteFrameState *sprite, ActorRecord *actor,
                                        s16 height_offset) {
    s16 sampled_height;
    u16 *x_table;
    u16 cell_flags;
    u16 *flags_out;
    s32 direction;
    u32 x_shifted;
    u32 y_shifted;
    s32 x_base;
    s32 y_base;
    u16 x_pos;
    s32 y_pos;
    u16 height;
    s16 room_index;
    s32 dest_height;
    s32 signed_height;
    s32 move_result;
    s32 shifted_height;

    direction = (move_angle >> DIRECTION_SHIFT) & DIRECTION_MASK;
    height = actor->creature.ground_height;
    x_shifted = tile_origin(sprite->tile_x);
    y_shifted = tile_origin(sprite->tile_y);
    x_base = x_shifted + TILE_SIZE / 2;
    y_base = y_shifted + TILE_SIZE / 2;

    if (check_diagonal_side_height(direction, x_base >> TILE_SHIFT, y_base >> TILE_SHIFT,
                                   height - height_offset) != 0) {

        flags_out = &cell_flags;
        x_table = direction_x_offsets;
        x_pos = x_table[direction] + x_base;
        y_pos = direction_y_offsets[direction] + y_base;
        if (get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y, direction,
                                                flags_out) == CELL_KIND_EMPTY) {
            return MOVE_BLOCKED;
        }

        if (sprite->room_index < 0) {
            room_index = find_active_room_at_tile(
                (u16)(sprite->tile_x +
                      dir_step_x[direction]),
                (u16)(sprite->tile_y +
                      dir_step_y[direction]));
            if (room_index >= 0 &&
                (dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM) &&
                !(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
                return MOVE_BLOCKED;
            }
        }

        if (cell_flags & (TILE_BLOCKED | TILE_HOVER_ONLY | TILE_HOLY_BEAM)) {
            return MOVE_BLOCKED;
        }

        if (cell_flags & TILE_OCCUPANT_COUNT_MASK) {
            s32 y_coord;
            s32 x_coord;

            if (!(cell_flags & TILE_CHECK_HEIGHT)) {
                move_result = MOVE_OCCUPIED;
                return move_result;
            }
            x_pos &= 0xFFFF;
            x_coord = x_pos;
            y_coord = y_pos & 0xFFFF;
            sampled_height = sample_terrain_surface_height(x_coord, y_coord, height - height_offset);
            if (find_eligible_actor_at_tile_and_height(actor, x_pos >> TILE_SHIFT, y_coord >> TILE_SHIFT,
                                                       sampled_height)) {
                move_result = MOVE_OCCUPIED;
                return move_result;
            }
        } else {
            sampled_height = sample_terrain_surface_height(x_pos, y_pos,
                                                           height - height_offset);
        }

        shifted_height = sampled_height << 16;
        dest_height = shifted_height >> 16;
        if (dest_height >= TERRAIN_NO_FLOOR) {
            return MOVE_BLOCKED;
        }
        shifted_height = (u32)height << 16;
        signed_height = shifted_height >> 16;
        if (dest_height == signed_height) {
            return MOVE_LEVEL;
        }
        if (signed_height < dest_height) {
            return MOVE_DOWN;
        }
        return MOVE_UP;
    }
    return MOVE_BLOCKED;
}

/* Results of check_directional_move_and_terrain for a step in the chosen direction. */
enum DirectionalMoveResult {
    DIRECTIONAL_MOVE_UNAVAILABLE = -1, /* Refuse an off-map or occupied tile or one without a reachable floor */
    DIRECTIONAL_MOVE_CLEAR = 1, /* The step succeeds at any accepted floor height */
};

/* Check a directional move against map bounds, collisions, monsters, and floor height. */
s16 check_directional_move_and_terrain(s16 move_angle, SpriteFrameState *sprite, ActorRecord *body, u16 height_offset) {
    u16 cell_flags;
    s16 room_index;
    /* The actor query can use ground height, but the final test needs the original sample. */
    s16 sampled_height;
    s32 target_height;
    s16 direction_bits;
    short *x_steps;
    s32 direction;
    s32 tile_or_world_y;
    s32 center_x;
    u32 target_x;
    u32 step;
    u32 tile_y;
    s16 clearance_result;
    s32 coord_or_height;
    s32 next_x;
    MapGrid *map_limits;
    short *x_step;
    short *y_step;
    u16 height;
    u32 target_y_u16;
    u32 center_y;
    u8 direction_arg;
    s16 direction_copy;
    s32 query_tile_x;
    s32 y_or_direction;
    u16 *cell_flags_out;
    u16 sprite_tile_x;
    u16 sprite_tile_y;

    /* The movement flags select one of eight tile offsets. */
    direction_bits = (move_angle >> DIRECTION_SHIFT) & DIRECTION_MASK;
    direction_arg = direction_bits;
    direction = direction_bits;
    x_steps = dir_step_x;
    x_step = x_steps + direction;
    coord_or_height = sprite->tile_x;
    step = (u16)*x_step;
    direction_copy = direction_arg;
    target_x = coord_or_height + step;
    map_limits = &g_game_work.map;
    next_x = target_x & 0xFFFF;
    if (next_x != 0) {
        if (((1 << map_limits->shiftX) - 1) >= next_x) {
            y_step = &dir_step_y[direction];
            coord_or_height = sprite->tile_y;
            step = (u16)*y_step;
            tile_or_world_y = coord_or_height + step;
            coord_or_height = tile_or_world_y & 0xFFFF;
            if (coord_or_height != 0) {
                if (((1 << map_limits->shiftY) - 1) >= coord_or_height) {
                    sprite_tile_x = sprite->tile_x;
                    sprite_tile_y = sprite->tile_y;
                    coord_or_height = sprite_tile_x;
                    tile_y = sprite_tile_y;
                    height = body->creature.ground_height;
                    coord_or_height <<= TILE_SHIFT;
                    center_x = coord_or_height + TILE_SIZE / 2;
                    query_tile_x = (s16)center_x >> TILE_SHIFT;
                    tile_y <<= TILE_SHIFT;
                    center_y = tile_y + TILE_SIZE / 2;
                    y_or_direction = (s16)center_y >> TILE_SHIFT;
                    coord_or_height = (s16)(height - height_offset);
                    clearance_result = clearance_word_coords(direction_copy, query_tile_x, y_or_direction,
                                                             coord_or_height);
                    if (clearance_result != 0) {
                        y_or_direction = direction;
                        cell_flags_out = &cell_flags;
                        target_x = direction_x_offsets[direction] + center_x;
                        tile_or_world_y = direction_y_offsets[direction] + center_y;
                        get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y,
                                                            y_or_direction, cell_flags_out);
                        if ((cell_flags & (TILE_BLOCKED | TILE_HOLY_BEAM)) != 0) {
                            clearance_result = MOVE_BLOCKED;
                            return MOVE_BLOCKED;
                        }
                    } else {
                        clearance_result = MOVE_BLOCKED;
                        return MOVE_BLOCKED;
                    }
                    if (!((sprite->room_index >= 0) ||
                          (room_index = find_active_room_at_tile((sprite->tile_x + (u16)*x_step) & 0xFFFF,
                                                                 (sprite->tile_y + (u16)*y_step) & 0xFFFF),
                           (room_index < 0)) ||
                          !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM) ||
                          (clearance_result = MOVE_BLOCKED, ((body->creature.state_flags & ACTOR_PLAYER_SIDE) != 0)))) {
                        return MOVE_BLOCKED;
                    }
                    if (cell_flags & TILE_OCCUPANT_COUNT_MASK) {
                        target_x &= 0xFFFF;
                        if (cell_flags & TILE_CHECK_HEIGHT) {
                            u16 sample_x;
                            sample_x = target_x;
                            /* BYTES: target_x has 16 bits already. Without writing it back, it and sprite swap registers. */
                            target_x = sample_x;
                            target_y_u16 = tile_or_world_y & 0xFFFF;
                            sampled_height = sample_terrain_surface_height(
                                sample_x, target_y_u16, height - height_offset);
                            query_tile_x = target_x >> TILE_SHIFT;
                            y_or_direction = target_y_u16 >> TILE_SHIFT;
                            target_height = sampled_height;
                            if (target_height > TERRAIN_NO_FLOOR) {
                                target_height = body->creature.ground_height;
                            }
                            if (find_eligible_actor_at_tile_and_height(body, query_tile_x, y_or_direction,
                                                                       target_height) != NULL) {
                                return MOVE_OCCUPIED;
                            }
                        } else {
                            return MOVE_OCCUPIED;
                        }
                    } else {
                        sampled_height = sample_terrain_surface_height(
                            target_x, tile_or_world_y, height - height_offset);
                    }
                } else {
                    return DIRECTIONAL_MOVE_UNAVAILABLE;
                }
            } else {
                return DIRECTIONAL_MOVE_UNAVAILABLE;
            }
        } else {
            return DIRECTIONAL_MOVE_UNAVAILABLE;
        }
    } else {
        return DIRECTIONAL_MOVE_UNAVAILABLE;
    }
    if (sampled_height > TERRAIN_NO_FLOOR) {
        return DIRECTIONAL_MOVE_UNAVAILABLE;
    }
    return DIRECTIONAL_MOVE_CLEAR;
}

/* Checks the adjacent tile and classifies its height relative to the source height. */
s16 classify_adjacent_tile_height(u32 direction_bits, ObjectPosition *position, SpriteFrameState *sprite,
                                  u32 source_height, s32 height_offset) {
    u16 tile_flags;
    s16 target_height;
    s16 initial_height;
    s16 saved_height;
    u32 direction;
    s32 y;
    s32 x;
    u16 wrapped_x;
    u16 wrapped_y;
    s32 level_result;
    ActorRecord *occupant;

    direction = (direction_bits >> DIRECTION_SHIFT) & DIRECTION_MASK;
    x = (u16)position->x.w.i;
    y = (u16)position->y.w.i;
    initial_height = source_height - height_offset;
    saved_height = source_height;
    if (check_diagonal_side_height(direction, x >> TILE_SHIFT, y >> TILE_SHIFT, initial_height) == 0) {
        return STEP_BLOCKED;
    }
    target_height = initial_height;

    x += dir_step_x[direction] << TILE_SHIFT;
    y += dir_step_y[direction] << TILE_SHIFT;
    if (get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y, direction,
                                            &tile_flags) == CELL_KIND_EMPTY) {
        return STEP_NONE;
    }
    if (tile_flags & TILE_BLOCKED) {
        return STEP_BLOCKED;
    }
    if (tile_flags & TILE_HOVER_ONLY) {
        return STEP_NONE;
    }

    if (tile_flags & TILE_OCCUPANT_COUNT_MASK) {
        wrapped_x = x;
        wrapped_y = y;
        target_height = sample_terrain_surface_height(wrapped_x, wrapped_y, target_height);
        x = wrapped_x;
        y = wrapped_y;
        occupant = find_eligible_actor_at_tile_and_height(primary_actor_record, x >> TILE_SHIFT, y >> TILE_SHIFT,
                                                          target_height);
        if (occupant != NULL) {
            if (occupant->creature.state_flags & ACTOR_PLAYER_SIDE) {
                if (!(occupant->creature.state_flags &
                      (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP | ACTOR_CONFUSED))) {
                    if (!(occupant->creature.property_flags & ACTOR_CHARGED)) {
                        if (*(s16 *)&occupant->creature.turn_fraction +
                                ((occupant->creature.turn_speed * g_dungeon_status.turn_scale) >>
                                 TURN_SCALE_FRACTION_BITS) <
                            0x100) {
                            return STEP_OCCUPIED;
                        }
                    } else {
                        return STEP_OCCUPIED;
                    }
                } else {
                    return STEP_OCCUPIED;
                }
            } else {
                return STEP_OCCUPIED;
            }
        }
    } else {
        target_height = sample_terrain_surface_height(x, y, target_height);
    }

    if (target_height < TERRAIN_NO_FLOOR) {
        level_result = STEP_LEVEL;
        if (target_height == saved_height) {
            return level_result;
        }
        if (saved_height < target_height) {
            if ((target_height - saved_height) > 2 * HEIGHT_STEP) {
                return STEP_DROP;
            }
            return STEP_DOWN;
        }
        return STEP_UP;
    }
    return STEP_BLOCKED;
}

typedef unsigned long uptr;

/* Checks the facing cell for valid terrain flags and an acceptable height. */
s16 can_push_adjacent_actor(ActorRecord *pusher, ActorRecord *actor, s16 tile_x, s16 tile_y,
                            s16 initial_height) {
    DungeonGenerationCell *map;
    MapGrid *map_state;
    s16 height;
    s32 direction;
    s16 next_x;
    s16 next_y_sum;
    s16 next_y;
    s16 cell_index;

    map = g_game_work.map.cells;
    map_state = &g_game_work.map;
    direction = FACING_DIRECTION(pusher->creature.facing);
    if (!(actor->creature.property_flags & ACTOR_PUSHABLE) ||
        (height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y), initial_height),
         height >= TERRAIN_NO_FLOOR)) {
        return 0;
    }

    next_x = tile_x + dir_step_x[direction];
    next_y_sum = tile_y + dir_step_y[direction];
    next_y = next_y_sum;
    cell_index = next_x + (next_y << map_state->shiftX);

    if (!(map[cell_index].flags & (TILE_OCCUPANT_COUNT_MASK | TILE_BLOCKED))) {
        if (map[cell_index].kind != CELL_KIND_EMPTY) {
            if (sample_terrain_surface_height(tile_center(next_x), tile_center(next_y), height) < TERRAIN_NO_FLOOR) {
                return 1;
            }
        }
    }
    return 0;
    return 1;
}

/* Returns how many tiles a throw travels: to an occupied tile, short of an obstacle, or max_steps + 1. May set up a
 * Barong's catch. */
s32 measure_distance_and_check_barong_catch(u32 direction_flags, ObjectPosition *origin, SpriteFrameState *sprite,
                                            u16 max_steps) {
    u16 tile_flags;
    s32 direction_index;
    s32 direction;
    s16 height_result;
    s16 step;
    s32 world_y;
    s32 world_x;
    s32 tile_x;
    s32 tile_y;
    ActorRecord *occupant;

    step = 1;
    thrown_item_barong_catch = 0;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    direction_index = (direction_flags >> DIRECTION_SHIFT) & DIRECTION_MASK;
    world_x = tile_origin(tile_x) | TILE_SIZE / 2;
    world_y = tile_origin(tile_y) | TILE_SIZE / 2;
    if ((s16)max_steps > 0) {
        direction = direction_index;
        do {
            if (is_map_coordinate_out_of_bounds(tile_x, tile_y) != 0) {
                return (s16)(step - 1);
            }
            if (get_offset_map_cell_value_and_flags(tile_x, tile_y, direction, &tile_flags) != CELL_KIND_EMPTY) {
                tile_x += (u16)dir_step_x[direction];
                tile_y += (u16)dir_step_y[direction];
                if (tile_flags & TILE_OCCUPANT_COUNT_MASK) {
                    ActorRecord *player;

                    player = &dungeon_player_actor->actor;
                    occupant =
                        tile_finder_words(player, tile_x & 0xFFFF, tile_y & 0xFFFF, player->creature.ground_height);
                    if (occupant != NULL) {
                        if (occupant->creature.species == MONSTER_BARONG) {
                            if (!(occupant->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY))) {
                                if ((s8)dungeon_player_actor->carried_or_pushed_object->creature.species < 0) {
                                    thrown_item_barong_catch = 1;
                                    occupant->creature.property_flags |= ACTOR_EVENT_PENDING;
                                }
                            }
                        }
                    }
                    return (s16)step;
                }
                world_x += direction_x_offsets[direction];
                world_y += direction_y_offsets[direction];
                height_result = sample_terrain_surface_height(world_x, world_y, origin->z.w.i);
                if (height_result >= TERRAIN_NO_FLOOR) {
                    return (s16)(step - 1);
                }
            } else {
                return (s16)(step - 1);
            }
            step++;
        } while (step <= (s16)max_steps);
    }
    return (s16)step;
}

/* Checks the neighboring tile in the encoded direction for blocking flags and height. */
s16 check_neighbor_tile_blocking(u32 direction_bits, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 tile_flags;
    s32 direction;
    s16 next_x;
    s16 next_y;

    direction = (direction_bits >> DIRECTION_SHIFT) & DIRECTION_MASK;
    if (get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y, direction,
                                            &tile_flags) != CELL_KIND_EMPTY) {
        if (tile_flags & TILE_BLOCKED) {
            return 0;
        }
        next_x = sprite->tile_x + (u16)dir_step_x[direction];
        next_y = sprite->tile_y + (u16)dir_step_y[direction];
        if (sample_terrain_surface_height(tile_origin(next_x) | TILE_SIZE / 2, tile_origin(next_y) | TILE_SIZE / 2,
                                          (position->z.v + position->velocity_z.v * 2) >> 16) <
            TERRAIN_NO_FLOOR) {
            return 1;
        }
    } else {
        return 1;
    }
    return 0;
}

/* Finds an eligible actor at the target tile whose ground height differs from the given height by less than 64. */
ActorRecord *find_eligible_actor_at_tile_and_height(ActorRecord *actor, s32 x, s32 y_in, s16 height) {
    u16 y;
    u16 flags;
    ActorRecord *sentinel;
    SpriteFrameState *sprite;
    s32 height_delta;
    u16 target_x;
    s16 target_height;

    target_x = x;
    target_height = height;
    y = y_in;
    if (get_offset_map_cell_value_and_flags(x - 1, y, MAP_DIR_POS_X, &flags) == CELL_KIND_EMPTY) {
        return NULL;
    }
    if (!(flags & TILE_OCCUPANT_COUNT_MASK)) {
        return NULL;
    }
    sentinel = actor;
    actor = NODE_BODY(actor->creature.next_actor_header);
    while (actor != sentinel) {
        sprite = NODE_HEADER(actor)->sprite;
        if (sprite->tile_x == target_x && sprite->tile_y == y) {
            height_delta = actor->creature.ground_height - target_height;
            if (height_delta < 0) {
                height_delta = -height_delta;
            }
            if (height_delta < ATTACK_HEIGHT_REACH && check_actor_targetable(actor) != 0) {
                return actor;
            }
        }
        actor = NODE_BODY(actor->creature.next_actor_header);
    }
    return NULL;
}

/* Finds an eligible actor on the tile whose ground height is less than 64 units from the target height. */
ActorRecord *find_object_near_tile_height(s32 tile_x_in, s32 tile_y_in, s32 target_height_in) {
    u16 tile_x = tile_x_in;
    u16 tile_y = tile_y_in;
    s16 target_height = target_height_in;
    u16 flags;
    s32 height_delta;
    ActorRecord *first_object;
    ActorRecord *object;
    SpriteFrameState *sprite;

    if (get_offset_map_cell_value_and_flags(tile_x - 1, tile_y, MAP_DIR_POS_X, &flags) == CELL_KIND_EMPTY) {
        return NULL;
    }
    if (!(flags & TILE_OCCUPANT_COUNT_MASK)) {
        return NULL;
    }

    object = &dungeon_player_actor->actor;
    first_object = object;
    do {
        sprite = NODE_HEADER(object)->sprite;
        if (sprite->tile_x == tile_x &&
            sprite->tile_y == tile_y) {
            height_delta = object->creature.ground_height - target_height;
            if (height_delta < 0) {
                height_delta = -height_delta;
            }
            if (height_delta < ATTACK_HEIGHT_REACH &&
                check_actor_targetable(object) != 0) {
                return object;
            }
        }
        object = NODE_BODY(object->creature.next_actor_header);
    } while (object != first_object);
    return NULL;
}

/* Finds an eligible entry at the requested coordinates after checking that tile's cell flags. */
ActorRecord *find_eligible_entry_at_coordinates(ActorRecord *entry, s32 input_x, s32 input_y) {
    s16 x = input_x;
    s16 y = input_y;
    u16 tile_flags;
    ActorRecord *list_head;
    u16 tile_x;
    u16 tile_y;
    tile_x = x;
    tile_y = y;
    list_head = entry;
    if ((get_offset_map_cell_value_and_flags(tile_x - 1, y, MAP_DIR_POS_X, &tile_flags) == CELL_KIND_EMPTY) ||
        ((tile_flags & TILE_OCCUPANT_COUNT_MASK) != 0)) {
        entry = NODE_BODY(entry->creature.next_actor_header);
        if (entry != list_head) {
            do {
                SpriteFrameState *sprite = NODE_HEADER(entry)->sprite;
                if ((sprite->tile_x == tile_x) && (sprite->tile_y == tile_y) &&
                    (check_actor_targetable(entry) != 0)) {
                    return entry;
                }
                entry = NODE_BODY(entry->creature.next_actor_header);
            } while (entry != list_head);
        }
    }
    return NULL;
}

/* Returns the actor on the tile, or an object made from its floor item, for the actor to lift; 0 if none or blocked,
 * LIFT_TARGET_NOT_CREATED on failure. Records what the player holds. */
void *take_lift_target_at_tile(ActorRecord *actor, s16 target_x, s16 target_y) {
    ActorRecord **active_source;
    ActorRecord *occupant;
    DungeonItemEntry *entry;
    s16 x;
    s32 y;
    s32 familiar_index;
    s32 probe_result;
    s32 direction;
    s32 item_index;
    s32 item_word;
    DroppedItemNode *created;
    u16 tile_x;
    u16 tile_y;

    direction = FACING_DIRECTION(actor->creature.facing);

    probe_result = check_diagonal_side_height(direction,
                                              target_x - dir_step_x[direction],
                                              target_y - dir_step_y[direction],
                                              actor->creature.ground_height - HEIGHT_STEP);
    tile_x = target_x;
    tile_y = target_y;
    probe_result <<= 16;
    active_source = &primary_actor_record;
    if (probe_result == 0) {
        return NULL;
    }

    occupant = tile_finder_words(actor, tile_x, tile_y, actor->creature.ground_height);
    if (occupant != NULL) {
        if ((occupant->creature.property_flags & ACTOR_LIFTABLE) && actor == *active_source) {
            held_item_record.subtype = occupant->creature.species;
            held_item_record.kind = ITEM_KIND_FAMILIAR;
            familiar_index = FAMILIAR_RECORD_LIFTED;
            if (occupant->creature.property_flags & ACTOR_PARTY_MEMBER) {
                familiar_index = find_familiar_slot_index(occupant);
                if ((s16)familiar_index < 0) {
                    familiar_index = FAMILIAR_RECORD_LIFTED;
                }
            }
            held_item_record.flags = familiar_index;
            held_item_record.amount = 0;
        }
        return occupant;
    }

    x = target_x;
    y = target_y;
    item_index = find_floor_item_at_tile_and_height(x, y, actor->creature.ground_height);
    if (item_index >= 0) {
        entry = &dungeon_ground_items[item_index];
        created = create_carryable_item_object(actor, NODE_HEADER(actor)->position,
                                               NODE_HEADER(actor)->sprite, actor, entry, item_index);
        if (created == NULL) {
            return LIFT_TARGET_NOT_CREATED;
        }
        created->body.source_actor = actor;
        if (actor == *active_source) {
            item_word = *(s32 *)entry;
            created->body.item = &held_item_record;
            *(s32 *)&held_item_record = item_word;
        }
        entry->kind = ITEM_KIND_NONE;
        entry->subtype = 0;
        update_map_cell_flags_with_item_limit(x, y, TILE_HAS_ITEM);
        created->body.property_flags |= ACTOR_LIFTABLE;
        created->body.state_flags |= ACTOR_PLAYER_SIDE;
        return &created->body;
    }
    return NULL;
}

/* If another actor holds the tile, takes a valid tile nearby and returns 1, or returns 2 if there is none; returns 0
 * if the tile is free. */
s16 move_actor_off_occupied_tile(SpriteFrameState *sprite, ActorRecord *actor) {
    s16 next_x;
    s16 next_y;
    ActorRecord *target;

    target =
        find_eligible_actor_at_tile_and_height(actor, sprite->tile_x, sprite->tile_y, actor->creature.ground_height);
    if (target != NULL) {
        if (get_entity_effect_value(&target->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            if (find_valid_nearby_position(actor, sprite->tile_x, sprite->tile_y,
                                           &next_x, &next_y) != 0) {
                sprite->tile_x = next_x;
                sprite->tile_y = next_y;
                return OVERLAP_RELOCATED;
            }
            return OVERLAP_NO_SPACE;
        }
    }
    return OVERLAP_NO_CHANGE;
}

/* Adds the supplied tile offset to the center coordinate. */
static __inline__ s16 offset_tile(u16 center, u16 offset) {
    return center + offset;
}

/* Scratchpad byte offsets and clear size for find_valid_nearby_position. */
enum NearbyOccupancyLayout {
    NEARBY_CENTER_SLOT = 0, /* Record occupancy of the requested tile itself */
    NEARBY_INNER_BASE = 1, /* The eight adjacent tiles follow the center byte */
    NEARBY_OCCUPANCY_WORDS = 7, /* Clear enough whole words for all 25 occupancy bytes */
    NEARBY_OUTER_BASE = 9, /* The perimeter two tiles away follows the eight adjacent tiles */
};

/* Find an unoccupied valid position at the target or within two tiles. */
s16 find_valid_nearby_position(ActorRecord *actor_cursor, s16 target_x, s16 target_y, s16 *out_x, s16 *out_y) {
    u16 tile_flags;
    u8 *occupied;
    u16 search_seed;
    ActorRecord *actor;
    s32 near_base_x;
    SpriteFrameState *sprite;
    s32 object_x;
    s32 object_y;
    s32 delta_x;
    s32 delta_y;
    s32 tile_distance;
    s32 height_gap;
    s32 y_distance;
    s16 slot;
    s32 near_dir;
    s32 far_dir;
    s16 attempts;
    s32 center_x;
    s32 center_y;
    s32 base_coord; /* the row of the target in the first search, its column in the second */
    s32 far_base_y;
    s32 include_player_first;
    s16 scan_self_once;

    occupied = (u8 *)0x1F800000;
    if (actor_cursor != NULL) {
        actor = actor_cursor;
        include_player_first = 0;
    } else {
        actor = &dungeon_player_actor->actor;
        include_player_first = 1;
        actor_cursor = NODE_BODY(actor->creature.previous_actor_header);
    }
    zero_words(occupied, NEARBY_OCCUPANCY_WORDS);
    actor_cursor = NODE_BODY(actor_cursor->creature.next_actor_header);
    while (actor_cursor != actor || (scan_self_once = include_player_first) != 0) {
        sprite = NODE_HEADER(actor_cursor)->sprite;
        object_x = sprite->tile_x;
        object_y = sprite->tile_y;
        delta_x = target_x - object_x;
        tile_distance = __builtin_abs(delta_x);
        delta_y = target_y - object_y;
        y_distance = __builtin_abs(delta_y);
        include_player_first = 0;
        if (tile_distance < y_distance) {
            tile_distance = y_distance;
        }
        if (tile_distance < 3) {
            if (tile_distance == 0) {
                slot = NEARBY_CENTER_SLOT;
            } else if (tile_distance == 1) {
                slot = NEAREST_DIRECTION(ratan2(object_y - target_y, object_x - target_x)) + NEARBY_INNER_BASE;
            } else {
                slot = (((ratan2(object_y - target_y, object_x - target_x) + 128) >> 8) & OUTER_RING_MASK) +
                       NEARBY_OUTER_BASE;
            }
            height_gap = get_actor_height_difference(actor, actor_cursor);
            if (height_gap < 0) {
                height_gap = -height_gap;
            }
            if (height_gap < ATTACK_HEIGHT_REACH) {
                occupied[slot] = 1;
            }
        }

        actor_cursor = NODE_BODY(actor_cursor->creature.next_actor_header);
    }

    if (occupied[NEARBY_CENTER_SLOT] == 0) {
        center_x = target_x;
        center_y = target_y;
        if ((is_map_coordinate_out_of_bounds(target_x, target_y) == 0) &&
            (get_offset_map_cell_value_and_flags(target_x - 1, center_y, MAP_DIR_POS_X,
                                                 &tile_flags) != CELL_KIND_EMPTY) &&
            ((tile_flags & TILE_BLOCKED) == 0) &&
            ((tile_flags & TILE_HOVER_ONLY) == 0 || (actor_cursor->creature.state_flags & ACTOR_HOVERING) != 0) &&
            (sample_terrain_surface_height(tile_center(center_x), tile_center(center_y),
                                           actor->creature.ground_height - HEIGHT_STEP) < TERRAIN_NO_FLOOR)) {
            *out_x = target_x;
            *out_y = target_y;
            return 1;
        }
    }

    attempts = 0;
    near_base_x = target_x;
    search_seed = g_dungeon_status.turn_counter;
    base_coord = target_y;
    slot = search_seed & DIRECTION_MASK;
    do {
        near_dir = slot;
        if (*(occupied + near_dir + NEARBY_INNER_BASE) == 0) {
            if (is_map_coordinate_out_of_bounds(target_x + dir_step_x[near_dir], target_y + dir_step_y[near_dir]) ==
                    0 &&
                get_offset_map_cell_value_and_flags(near_base_x, base_coord, near_dir, &tile_flags) !=
                    CELL_KIND_EMPTY &&
                (tile_flags & TILE_BLOCKED) == 0 &&
                ((tile_flags & TILE_HOVER_ONLY) == 0 || (actor_cursor->creature.state_flags & ACTOR_HOVERING) != 0) &&
                sample_terrain_surface_height(tile_center(near_base_x + dir_step_x[near_dir]),
                                              tile_center(base_coord + dir_step_y[near_dir]),
                                              actor->creature.ground_height - HEIGHT_STEP) < TERRAIN_NO_FLOOR) {
                *out_x = target_x + dir_step_x[near_dir];
                *out_y = target_y + dir_step_y[near_dir];
                return 1;
            }
        }
        attempts++;
        slot = (slot + 1) & DIRECTION_MASK;
    } while (attempts < DIRECTION_COUNT);

    attempts = 0;
    base_coord = target_x;
    search_seed = g_dungeon_status.turn_counter;
    far_base_y = target_y;
    slot = search_seed & OUTER_RING_MASK;
    do {
        far_dir = slot;
        if (*(occupied + far_dir + NEARBY_OUTER_BASE) == 0) {
            if (is_map_coordinate_out_of_bounds(offset_tile(target_x, outer_ring_dx[far_dir]),
                                                offset_tile(target_y, outer_ring_dy[far_dir])) == 0 &&
                get_offset_map_cell_value_and_flags(target_x + outer_ring_dx[far_dir] - 1,
                                                    target_y + outer_ring_dy[far_dir], MAP_DIR_POS_X,
                                                    &tile_flags) != CELL_KIND_EMPTY &&
                (tile_flags & TILE_BLOCKED) == 0 &&
                ((tile_flags & TILE_HOVER_ONLY) == 0 || (actor_cursor->creature.state_flags & ACTOR_HOVERING) != 0) &&
                sample_terrain_surface_height(tile_center(base_coord + outer_ring_dx[far_dir]),
                                              tile_center(far_base_y + outer_ring_dy[far_dir]),
                                              actor->creature.ground_height - HEIGHT_STEP) < TERRAIN_NO_FLOOR) {
                *out_x = target_x + outer_ring_dx[far_dir];
                *out_y = target_y + outer_ring_dy[far_dir];
                return 1;
            }
        }
        attempts++;
        slot = (slot + 1) & OUTER_RING_MASK;
    } while (attempts < OUTER_RING_COUNT);
    return 0;
}
