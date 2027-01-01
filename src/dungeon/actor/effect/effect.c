/* Find, place and draw dungeon items, handle throws and keep track of unidentified items. */
/* Find, place and draw dungeon items, handle throws and keep track of unidentified items. */
#include "script_symbols.h"
#include "dungeon/actor/attachment_frames.h"
#include "engine/texture/sprite_part_list.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/data.h"
#include "dungeon/player/saved_held_item_data.h"
#include "shared/game_state.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/item.h"
#include "dungeon/item/message/buffer.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/system/random_range.h"
#include "common.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "engine/node/registration.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/level.h"
#include "slus.h"
#include "dungeon/level/request_summit_movie_or_load_floor_module.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"

#include "sdk/abs.h"
struct ObjectNodeHeader;
#include "dungeon/level/outer_ring.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/effect/effect.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "modules/dungeon_engine_entity_effects_storage.h"
#include "dungeon/player/held_item_kind_data.h"
#include "slus/data.h"
#include "dungeon/effect.h"
#include "dungeon/player.h"
#include "engine/menu.h"
#include "engine/runtime.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "engine/node.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "shared/object_node.h"
#include "modules/dungeon_engine_entity_effects_abi_views.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/tracked_sprite.h"
#include "dungeon/item/category.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level/movement_limits.h"
#include "script_symbols.h"
#include "dungeon/system/random.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/generation_cell.h"

#define FLOOR_FILTER_KIND_MASK 0xFF
#define ITEM_PICKUP_ROLL_MASK 3

/* A ground item search uses a signed index for the nearest or matching entry. */
#define GROUND_ITEM_NOT_FOUND (-1) /* No active item satisfies the position or room filter */

/* Finds the nearest matching floor item in the sprite's room and writes its coordinates. */
s16 find_nearest_floor_item_in_room(SpriteFrameState *sprite, s32 filter, s16 *out_x, s16 *out_y) {
    s16 best_distance;
    s16 best_index;
    s32 i;
    s32 item_kind;
    s32 item_subtype;
    s32 x;
    s32 y;
    s16 dx;
    s16 dy;
    s16 distance;

    if (sprite->room_index < 0) {
        return 0;
    }
    best_distance = 256;
    best_index = GROUND_ITEM_NOT_FOUND;
    i = GROUND_ITEM_LAST_INDEX;
    item_kind = filter & FLOOR_FILTER_KIND_MASK;
    item_subtype = (s16)filter >> 8;
    for (; i >= 0; i--) {
        if (dungeon_ground_items[i].kind == item_kind &&
            (item_subtype == 0 || dungeon_ground_items[i].subtype == item_subtype)) {
            x = dungeon_ground_item_positions[i].x;
            y = dungeon_ground_item_positions[i].y;
            if ((s16)find_active_room_at_tile(x, y) == sprite->room_index) {
                dx = abs(x - sprite->tile_x);
                dy = abs(y - sprite->tile_y);
                distance = dx < dy ? dy : dx;
                if (best_distance > distance) {
                    best_distance = dx < dy ? dy : dx;
                    *out_x = x;
                    *out_y = y;
                    best_index = i;
                }
            }
        }
    }
    return best_index >= 0;
}

/* Clear active entries at the target coordinates and update their map tile. */
void remove_floor_items_at_tile(s16 target_x, s16 target_y) {
    DungeonItemPosition *item_position;
    DungeonItemEntry *item;
    s32 entry_index;
    s32 x;
    s32 y;
    u8 entry_x;
    u8 entry_y;

    entry_index = 0;
    x = target_x;
    y = target_y;
    item = dungeon_ground_items;
    item_position = dungeon_ground_item_positions;
    do {
        if (item->kind != ITEM_KIND_NONE) {
            entry_x = item_position->x;
            if (entry_x == x) {
                entry_y = item_position->y;
                if (entry_y == y) {
                    CLEAR_ITEM_ENTRY(item);
                    update_map_cell_flags_with_item_limit(entry_x, entry_y, TILE_HAS_ITEM);
                }
            }
        }
        item++;
        entry_index++;
        item_position++;
    } while (entry_index < GROUND_ITEM_COUNT);
}

/* Returns the index of the active ground item at the tile, less than 64 height units away, or -1. */
s16 find_floor_item_at_tile_and_height(s16 input_x, s16 input_y, s16 input_z) {
    s32 held_y;
    s32 entry_index;
    s32 y;
    u16 tile_flags;
    DungeonItemEntry *active_entry;
    DungeonItemPosition *position;
    s32 height_delta;
    s32 x;
    s32 z;

    get_offset_map_cell_value_and_flags(input_x - 1, held_y = input_y, MAP_DIR_POS_X, &tile_flags);
    entry_index = 0;
    if (!(tile_flags & TILE_HAS_ITEM)) {
        return GROUND_ITEM_NOT_FOUND;
    }
    x = input_x;
    y = held_y;
    z = input_z;
    for (; entry_index < GROUND_ITEM_COUNT; entry_index++) {
        active_entry = &dungeon_ground_items[entry_index];
        position = &dungeon_ground_item_positions[entry_index];
        if ((active_entry->kind != ITEM_KIND_NONE) && (position->x == x) && (position->y == y)) {
            height_delta = z - position->ground_height;
            if (height_delta < 0) {
                height_delta = 0 - height_delta;
            }
            if (height_delta < ATTACK_HEIGHT_REACH) {
                return entry_index;
            }
        }
    }
    return GROUND_ITEM_NOT_FOUND;
}

/* find_first_empty_floor_item_slot returns a free index or a failure marker. */
#define GROUND_ITEM_TABLE_FULL (-1) /* All ground item slots are occupied */

/* Returns the first entry index with a zero second byte among 64 entries, or -1. */
s16 find_first_empty_floor_item_slot(void) {
    DungeonItemEntry *entry;
    s32 entry_index;

    entry_index = 0;
    entry = dungeon_ground_items;
    do {
        if (entry->kind != ITEM_KIND_NONE) {
            entry_index++;
            entry++;
            continue;
        }
        return entry_index;
    } while (entry_index < GROUND_ITEM_COUNT);
    return GROUND_ITEM_TABLE_FULL;
}

/* Finds a free floor spot for an item on the tile or in the two rings around it, gives its tile and floor height and
 * returns 1, else 0. */
s16 find_valid_floor_item_position(s16 x, s16 y, s16 z, s16 *out_x, s16 *out_y, s16 *out_height) {
    u16 tile_flags;
    s16 ground_height;
    s32 i;
    s16 dir;

    if (get_offset_map_cell_value_and_flags(x - 1, y, MAP_DIR_POS_X, &tile_flags) != CELL_KIND_EMPTY &&
        !(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
        ground_height = sample_terrain_surface_height(tile_center(x), tile_center(y), z - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            *out_x = x;
            *out_y = y;
            *out_height = ground_height;
            return 1;
        }
    }

    dir = g_dungeon_status.turn_counter & DIRECTION_MASK;
    for (i = 0; i < DIRECTION_COUNT; i++, dir = (dir + 1) & DIRECTION_MASK) {
        if (get_offset_map_cell_value_and_flags(x, y, dir, &tile_flags) != CELL_KIND_EMPTY &&
            !(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
            ground_height = sample_terrain_surface_height(tile_center(x + dir_step_x[dir]),
                                                          tile_center(y + dir_step_y[dir]), z - HEIGHT_STEP);
            if (ground_height < TERRAIN_NO_FLOOR) {
                *out_x = x + dir_step_x[dir];
                *out_y = y + dir_step_y[dir];
                *out_height = ground_height;
                return 1;
            }
        }
    }

    dir = g_dungeon_status.turn_counter & OUTER_RING_MASK;
    for (i = 0; i < OUTER_RING_COUNT; i++, dir = (dir + 1) & OUTER_RING_MASK) {
        if (get_offset_map_cell_value_and_flags(x + outer_ring_dx[dir] - 1, y + outer_ring_dy[dir], MAP_DIR_POS_X,
                                                &tile_flags) != CELL_KIND_EMPTY &&
            !(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
            ground_height = sample_terrain_surface_height(tile_center(x + outer_ring_dx[dir]),
                                                          tile_center(y + outer_ring_dy[dir]), z - HEIGHT_STEP);
            if (ground_height < TERRAIN_NO_FLOOR) {
                *out_x = x + outer_ring_dx[dir];
                *out_y = y + outer_ring_dy[dir];
                *out_height = ground_height;
                return 1;
            }
        }
    }
    return 0;
}

/* Values of BouncingItemBody.state. */
enum BounceItemState {
    BOUNCE_ITEM_INIT = 0, /* The item resets its squash counter and starts the first of four squash ticks */
    BOUNCE_ITEM_SQUASH = 1, /* Widen and flatten the item for four ticks before it springs up */
    /* The item rises, narrows, stretches and dims until its width runs out and it disappears */
    BOUNCE_ITEM_RISE_AND_FADE = 2,
};

/* Updates a two-phase visual effect's size, brightness, and motion. */
void animate_item_squash_rise_and_fade(BouncingItemBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 phase;
    u16 tick;
    u16 shade;

    phase = effect->state;
    switch (phase) {
    case BOUNCE_ITEM_INIT:
        effect->remaining = 4;
        effect->squash_step = 0;
        effect->state++;
    /* fallthrough */
    case BOUNCE_ITEM_SQUASH:
        tick = ++effect->squash_step;
        sprite->scale_x += rsin((tick << 16) >> 11);
        sprite->scale_y -= rsin(effect->squash_step << 5);
        effect->remaining--;
        if (effect->remaining > 0) {
            break;
        }
        effect->state++;
        break;
    case BOUNCE_ITEM_RISE_AND_FADE:
        effect->squash_step--;
        if (effect->squash_step <= 0) {
            effect->squash_step = 1;
        }
        sprite->scale_x -= rsin(effect->squash_step << 5) * 2;
        sprite->scale_y += rsin(effect->squash_step << 5) * 4;
        position->velocity_z.v -= WORLD_UNITS(2);
        shade = sprite->color.c.b - 4;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        if ((s16)sprite->scale_x <= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    position->z.v += position->velocity_z.v;
}

/* Create an item at the tile center and supplied z for the squash, rise and fade animation. Return NULL if creation
 * fails. */
ObjectNodeHeader *create_rising_fading_item(s32 tile_x, s32 tile_y, s32 z, DungeonItemEntry *init_data) {
    ObjectNodeHeader *descriptor;
    BouncingItemBody *body;
    ObjectPosition *position;

    descriptor = create_item_render_object(&scene_object_list_anchor.next, init_data, 0, 0, 0);
    if (descriptor == NULL) {
        return NULL;
    }
    descriptor->update_callback = &animate_item_squash_rise_and_fade;
    position = descriptor->position;
    position->x.w.i = tile_center(tile_x);
    position->y.w.i = tile_center(tile_y);
    position->z.w.i = z;
    body = NODE_BODY(descriptor);
    body->item_descriptor = *(s32 *)init_data;
    return descriptor;
}

/* Move a flying item in even steps to its landing tile; on arrival add it to the floor's items, if a slot is free,
 * and remove this object. */
void move_item_to_floor_tile(ThrownItemBody *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 slot;
    s32 x;
    s32 y;
    s32 z;
    u16 height;
    DungeonItemPosition *entry;
    DungeonItemPosition *item_positions;

    x = position->x.v;
    position->x.v = x +
                    (((tile_center(obj->target_tile_x) << 16) - x) /
                     obj->remaining_steps);
    y = position->y.v;
    position->y.v = y +
                    (((tile_center(obj->target_tile_y) << 16) - y) /
                     obj->remaining_steps);
    z = position->z.v;
    position->z.v = z +
                    (((obj->target_height << 16) - z) / obj->remaining_steps);

    obj->remaining_steps--;
    if (obj->remaining_steps <= 0) {
        slot = free_entry_short();
        if (slot >= 0) {
            *(s32 *)&dungeon_ground_items[slot] = obj->item_descriptor;
            item_positions = dungeon_ground_item_positions;
            entry = &item_positions[slot];
            entry->x = obj->target_tile_x;
            entry->y = obj->target_tile_y;
            height = obj->target_height;
            entry->height = height;
            entry->ground_height = height;
            entry->sprite_source = sprite->source;
            set_tile_flags_or_count_occupant(obj->target_tile_x, obj->target_tile_y, TILE_HAS_ITEM);
            select_floor_entry_under_player(&reference_tile_object, &dungeon_player_actor->actor);
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
                /* flags is in the node header just before obj. A struct that includes the header does not
                 * match, so NODE_HEADER is used. */
        NODE_MARK_REMOVE(obj);
    }
}

/* Start the item at the source tile centre and height with four steps to its destination tile and height. Count the
 * flight as a pending action. */
ObjectNodeHeader *create_item_flight_to_tile(s32 tile_x, s32 tile_y, s32 height, DungeonItemEntry *payload_ptr,
                                             s32 target_tile_x, s32 target_tile_y, s32 target_height) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    ThrownItemBody *thrown_item;
    s32 payload;

    object = create_item_render_object(&scene_object_list_anchor.next, payload_ptr, 0, 0, 0);
    if (object == NULL) {
        return NULL;
    }
    object->update_callback = move_item_to_floor_tile;
    position = object->position;
    position->x.w.i = tile_center(tile_x);
    position->y.w.i = tile_center(tile_y);
    position->z.w.i = height;

    thrown_item = NODE_BODY(object);
    payload = *(s32 *)payload_ptr;
    thrown_item->remaining_steps = 4;
    thrown_item->target_tile_x = target_tile_x;
    thrown_item->target_tile_y = target_tile_y;
    thrown_item->item_descriptor = payload;
    thrown_item->target_height = target_height;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    return object;
}

/* Returns the sprite source of an item: a fixed one for eggs, else one looked up by kind and subtype. */
SpritePartCommand *get_item_sprite_source(DungeonItemEntry *item_data) {
    SpritePartCommand *result;

    if (item_data->kind == ITEM_KIND_EGG) {

        result = item_effect_descriptor;
    } else {
        result = get_item_icon(item_data->kind, item_data->subtype);
    }
    return result;
}

/* Drops an item on a free floor spot near the given tile and returns 1. With no spot or floor slot, says it is lost
 * and returns 0. */
s32 place_item_at_valid_floor_position(s16 x, s16 y, s16 z, SpritePartCommand *sprite_source, DungeonItemEntry *item) {
    s16 tile_x;
    s16 tile_y;
    s16 ground_height;
    void *output_start;
    u8 *output_cursor;
    s16 x_short;
    s16 y_short;
    s16 z_short;

    x_short = x;
    y_short = y;
    z_short = z;
    if (find_valid_floor_item_position(x_short, y_short, z_short,
                                       &tile_x, &tile_y, &ground_height) != 0) {
        s16 record_index;
        DungeonItemPosition *record;

        record_index = find_first_empty_floor_item_slot();
        if (record_index >= 0) {
            if (create_item_flight_to_tile(x_short, y_short, z_short, item,
                                           tile_x, tile_y, ground_height) == NULL) {
                *(s32 *)&dungeon_ground_items[record_index] = *(s32 *)item;
                record = &dungeon_ground_item_positions[record_index];
                record->x = tile_x;
                record->y = tile_y;
                record->ground_height = ground_height;
                record->height = ground_height;
                record->sprite_source = get_item_sprite_source(item);
                set_tile_flags_or_count_occupant(tile_x, tile_y, TILE_HAS_ITEM);
                select_floor_entry_under_player(&reference_tile_object, &dungeon_player_actor->actor);
            }
            return 1;
        }
    }

    create_rising_fading_item(x_short, y_short, z_short, item);
    output_cursor = get_unused_text_buffer();
    output_start = output_cursor;
    output_cursor = append_item_name_with_value(item, output_cursor);
    output_cursor = expand_text_control_codes(item_lost_message, output_cursor);
    clear_byte_and_advance(output_cursor);
    display_text_with_fullwidth_adjustment(output_start);
    return 0;
}

/* Create an object and initialize its render data to neutral color and unit scale. */
void create_floor_item_renderer(void) {
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(NODE_SPRITE);
    if (object != NULL) {
        render_data = object->sprite;
        object->update_callback = NULL;
        register_node(object, draw_floor_items);
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_data->scale_x = render_data->scale_y = ONE;
    }
}

static __inline__ void project_floor_item_quad(SpriteQuadScratch *scratch, POLY_FT4 *prim) {
    RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                  &scratch->vertices[2], &scratch->vertices[3],
                  &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                  &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                  &scratch->depth_cue, &scratch->gte_flag);
    prim->x0 = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
    prim->y0 = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
    prim->x1 = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
    prim->y1 = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
    prim->x2 = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
    prim->y2 = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
    prim->x3 = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
    prim->y3 = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
}

/* Draw visible entity sprite quads and their translucent shadows. */
s32 draw_floor_items(s32 unused0, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 item_slot;
    SpriteQuadScratch *scratch;
    GameWork *render_state;
    GpuContext *render_ctx;
    DungeonItemPosition *item_position;
    POLY_FT4 *prim;
    SpritePartCommand *part;
    s32 world_z, depth, angle_y_offset, sort_depth;
    s32 tex_left;
    s32 u_extent;
    s32 tex_top;
    s32 v_extent;
    s16 quad_left, quad_top, quad_right, quad_bottom;
    u8 offset_x_byte, offset_y_byte;
    struct {
        u16 a, b, c;
    } camera_angles;
    VECTOR shadow_scale;
    DungeonItemPosition *item_positions;
    MATRIX *rotation_matrix;
    MATRIX *transform;
    s32 view_remainder;

    scratch = SPRITE_SCRATCH;
    item_slot = 0;
    rotation_matrix = &scratch->matrix_D0;
    transform = &scratch->matrix_50;
    render_state = &g_game_work;
    render_ctx = g_game_work.draw_buffer;
    prim = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->matrix_D0.t[0] = 0;
    scratch->matrix_D0.t[1] = 0;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    camera_angles.a = render_state->view.camera_rotation.parts.camera_rotation_x;
    camera_angles.b = render_state->view.camera_rotation.parts.camera_rotation_y;
    camera_angles.c = render_state->view.camera_rotation.parts.viewAngle;

    do {
        if (dungeon_ground_items[item_slot].kind != ITEM_KIND_NONE) {
            item_positions = dungeon_ground_item_positions;
            item_position = item_positions + item_slot;
            scratch->position.vx = tile_center(item_position->x);
            scratch->position.vy = tile_center(item_position->y);
            world_z = (u16)item_position->ground_height;
            scratch->position.vz = world_z;
            part = item_position->sprite_source;
            item_position->height = world_z;
            depth = RotTransPers(&scratch->position, &scratch->screen_origin.word, &scratch->depth_cue,
                                 &scratch->gte_flag);
            scratch->sort_depth = depth;
            sprite_projection_matrix.t[2] = depth * SPRITE_Z_PER_OTZ;
            scratch->sort_depth -= 2;
            sort_depth = scratch->sort_depth;
            if ((u32)sort_depth < GPU_ORDER_DEPTH_COUNT) {
                PushMatrix();
                scratch->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
                scratch->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;
                scratch->angles.vx = sprite->angle_x;
                scratch->angles.vz = render_state->view.view_rotation_offset.vz + (sprite->angle_z - camera_angles.b);
                view_remainder = (camera_angles.c + 0x100) & 0x1FF;
                angle_y_offset = sprite->angle_y - 0x100;
                scratch->angles.vy = view_remainder + angle_y_offset;
                RotMatrix(&scratch->angles, rotation_matrix);
                CompMatrix(&sprite_projection_matrix, rotation_matrix, transform);
                SetTransMatrix(transform);
                SetRotMatrix(transform);
                for (;;) {
                    if (!(part->flags & SPRITE_PART_CALLBACK)) {
                        scratch->uv_u_start = part->data.texture.u0;
                        scratch->uv_u_extent = part->data.texture.width;
                        if (scratch->uv_u_start + scratch->uv_u_extent >= SPRITE_UV_LIMIT) {
                            scratch->uv_u_extent--;
                        }
                        scratch->uv_v_start = part->data.texture.v0;
                        scratch->uv_v_extent = part->data.texture.height;
                        if (scratch->uv_v_start + scratch->uv_v_extent >= SPRITE_UV_LIMIT) {
                            scratch->uv_v_extent--;
                        }
                        offset_x_byte = part->offset_x;
                        quad_left = (s8)offset_x_byte;
                        scratch->vertices[0].vx = scratch->vertices[2].vx = quad_left;
                        quad_right = quad_left + scratch->uv_u_extent;
                        scratch->vertices[1].vx = scratch->vertices[3].vx = quad_right;
                        offset_y_byte = part->offset_y;
                        quad_top = (s8)offset_y_byte;
                        scratch->vertices[0].vy = scratch->vertices[1].vy = quad_top;
                        quad_bottom = quad_top + scratch->uv_v_extent;
                        scratch->vertices[2].vy = scratch->vertices[3].vy = quad_bottom;
                        project_floor_item_quad(scratch, prim);
                        if (SPRITE_ON_SCREEN(prim->x0, prim->y0) |
                            SPRITE_ON_SCREEN(prim->x1, prim->y1) |
                            SPRITE_ON_SCREEN(prim->x2, prim->y2) |
                            SPRITE_ON_SCREEN(prim->x3, prim->y3)) {
                            u_extent = scratch->uv_u_extent;
                            tex_left = scratch->uv_u_start;
                            v_extent = scratch->uv_v_extent;
                            tex_top = scratch->uv_v_start;
                            scratch->uv_u_extent = u_extent + tex_left;
                            scratch->uv_v_extent = (v_extent + tex_top) << SPRITE_UV_COMPONENT_BITS;
                            scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u0 = scratch->uv_v_start + scratch->uv_u_start + (part->clut << 16);
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u1 = scratch->uv_v_start + scratch->uv_u_extent + ((s16)part->tpage << 16);
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u2 = scratch->uv_v_extent + scratch->uv_u_start;
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u3 = scratch->uv_v_extent + scratch->uv_u_extent;
                            if (scratch->matrix_50.m[0][0] >= SPRITE_UV_TRIM_SCALE) {
                                prim->u1 = prim->u3--;
                            }
                            if (scratch->matrix_50.m[1][1] >= SPRITE_UV_TRIM_SCALE) {
                                prim->v2 = prim->v3--;
                            }
                            if (prim->x0 > prim->x3) {
                                prim->u1--;
                                prim->u3--;
                            }
                            if (prim->y0 > prim->y3) {
                                prim->v2--;
                                prim->v3--;
                            }
                            prim->color.word = sprite->color.word;
                            SetPolyFT4(prim);
                            AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
                            prim++;
                            PushMatrix();
                            shadow_scale.vz = scratch->position.vz - 4;
                            shadow_scale.vz = ((shadow_scale.vz - scratch->position.vz) << 5) + ONE;
                            if (shadow_scale.vz < 0) {
                                shadow_scale.vz = 0;
                            }
                            scratch->angles.vy = 0;
                            shadow_scale.vx = shadow_scale.vz;
                            shadow_scale.vy = shadow_scale.vz / 2;
                            scratch->angles.vx = -camera_angles.a;
                            scratch->angles.vz = render_state->view.view_rotation_offset.vz - camera_angles.b;
                            RotMatrix(&scratch->angles, rotation_matrix);
                            CompMatrix(&sprite_projection_matrix, rotation_matrix, transform);
                            ScaleMatrix(transform, &shadow_scale);
                            SetTransMatrix(transform);
                            SetRotMatrix(transform);
                            scratch->vertices[0].vx += 6;
                            scratch->vertices[1].vx += 6;
                            project_floor_item_quad(scratch, prim);
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u0 = scratch->uv_v_start + scratch->uv_u_start + SHADOW_CLUT_PACKED;
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u1 = scratch->uv_v_start + scratch->uv_u_extent + ((s16)part->tpage << 16);
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u2 = scratch->uv_v_extent + scratch->uv_u_start;
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u3 = scratch->uv_v_extent + scratch->uv_u_extent;
                            if (prim->x0 > prim->x3) {
                                prim->u1--;
                                prim->u3--;
                            }
                            if (prim->y0 > prim->y3) {
                                prim->v2--;
                                prim->v3--;
                            }
                            prim->color.word = sprite->color.word;
                            SetPolyFT4(prim);
                            prim->color.c.cd |= GPU_CODE_SEMI_TRANS;
                            AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
                            prim++;
                            PopMatrix();
                        }
                    }
                    if ((s8)part->flags < 0) {
                        break;
                    }
                    part++;
                }
                PopMatrix();
            }
        }
        item_slot += 1;
    } while (item_slot < GROUND_ITEM_COUNT);
    render_state->draw_buffer->packetCursor = prim;
    return 0;
}

/* Create a sprite object with the supplied position and default color and scale. */
ObjectNodeHeader *create_item_render_object(ObjectNodeHeader **list_head, DungeonItemEntry *item, s16 x, s32 y, s16 z) {
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    object = alloc_list_node(NODE_WITH_SPRITE, list_head);
    if (object != NULL) {
        position = object->position;
        sprite = object->sprite;
        position->x.w.i = x;
        position->y.w.i = y;
        position->z.w.i = z;
        register_node(object, project_sprite_chain);
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = get_item_sprite_source(item);
        create_tracked_effect(object, TRACKED_SHADOW_STANDARD, NULL, NULL);
    }
    return object;
}

/* Removes an entry by shifting subsequent entries down and clearing the final slot. */
void compact_item_entry_table(s32 entry_index) {
    GameState *game_at_end;

    for (; entry_index < CARRIED_ITEM_LAST_INDEX; entry_index++) {
        GameState *game = GAME_STATE;

        game->item_list[entry_index] = game->item_list[entry_index + 1];
    }
    game_at_end = GAME_STATE;

    game_at_end->item_list[entry_index] = NULL;
}

static __inline__ void place_dropped_item(DroppedObjectMotionBody *body,
                                          ObjectPosition *position, SpriteFrameState *sprite) {
    s16 floor_z;

    floor_z = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                            tile_center(sprite->tile_y), position->z.w.i);
    if (floor_z > TERRAIN_NO_FLOOR) {
        floor_z = position->z.w.i;
    }
    place_item_at_valid_floor_position(sprite->tile_x, sprite->tile_y, floor_z,
                                       sprite->source, body->item);
}

#define TARGET_NEXT_THROW_TILE(body, sprite, direction) { \
    (sprite)->tile_x += dir_step_x[direction];            \
    (sprite)->tile_y += dir_step_y[direction];            \
    (body)->step_ticks = ITEM_THROW_TICKS_PER_TILE;       \
}

/* Updates an object's launch, movement, collisions, and landing. */
void update_thrown_or_dropped_item(DroppedObjectMotionBody *body, register ObjectPosition *motion,
                                   SpriteFrameState *sprite) {
    DroppedObjectMotionBody *object_data;
    SVECTOR offset;
    s16 move_ticks;
    s32 travel_steps;
    DungeonItemEntry *payload;
    s32 next_direction;
    s32 drop_direction;
    s16 direction;
    u16 drop_heading;
    s16 steps_left;
    u16 launch_heading;
    ActorRecord *launch_source;
    SpriteFrameState *source_sprite;
    SpriteBundle **resource;
    DropFrameSelection *selection;
    SpriteFrameState *dropper_sprite;
    ActorRecord *hit_object;
    ActorRecord *drop_source;
    s32 target_height;
    s32 height_delta;
    ActorRecord *player_actor;
    s16 attachment_z;
    s32 object_flags;
    s32 probe_z;

    object_data = body;
    payload = object_data->item;
    if ((payload == &held_item_record) && (held_item_record.kind == ITEM_KIND_NONE)) {
        object_data->item = &saved_held_item;
    }
    switch (body->state) {
    case DROPPED_ITEM_AT_SOURCE:
        if (object_data->state_flags & ACTOR_THROW_ACTIVE) {
            object_data->facing = object_data->carrier_or_attack_target->creature.facing;
            source_sprite = body->source_sprite;
            resource = source_sprite->animation_resource;
            selection = source_sprite->frameTable;
            if (get_sprite_attachment_offset(
                    (*resource)->parts.list.groups[selection->group_index].entries->source.commands,
                    source_sprite, &offset, 0) == NULL) {
                offset.vz = ITEM_THROW_DEFAULT_Z;
            }
            motion->z.w.i =
                body->source_position->z.w.i + offset.vz;
            sprite->tile_x = body->source_sprite->tile_x;
            sprite->tile_y = body->source_sprite->tile_y;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            body->state++;
            launch_source = object_data->carrier_or_attack_target;
            travel_steps = object_data->travel_steps;
            launch_heading = launch_source->creature.facing;
            object_data->movement_facing = launch_heading;
            direction = FACING_DIRECTION(launch_heading);
            if (travel_steps != 0) {
                s16 *x_steps = dir_step_x;
                s16 *y_steps = dir_step_y;
                target_height = sample_terrain_surface_height(
                    tile_center(sprite->tile_x + (x_steps[direction] * travel_steps)),
                    tile_center(sprite->tile_y + (y_steps[direction] * travel_steps)), motion->z.w.i);
                if (target_height < TERRAIN_NO_FLOOR) {
                    height_delta = target_height - motion->z.w.i;
                } else {
                    s32 start_height = motion->z.w.i;

                    height_delta = object_data->carrier_or_attack_target->creature.ground_height - start_height;
                }
                /* Spread each tile's vertical change over two ticks. */
                motion->velocity_z.v = (height_delta << 15) / object_data->travel_steps;
            }
            TARGET_NEXT_THROW_TILE(body, sprite, direction);
            return;
        }
        source_sprite = body->source_sprite;
        if ((get_sprite_attachment_offset(source_sprite->source, source_sprite, &offset, 0) != NULL) &&
            (object_data->state_flags & ACTOR_LIFTED)) {
            body->carried = 1;
            motion->x.w.i =
                (body->source_position->x.w.i + offset.vx);
            motion->y.w.i =
                (body->source_position->y.w.i + offset.vy);
            attachment_z = body->source_position->z.w.i + offset.vz;
            player_actor = primary_actor_record;
            motion->z.w.i = attachment_z + ITEM_CARRY_Z_OFFSET;
            object_data->ground_height = player_actor->creature.ground_height;
        } else if (body->carried == 0) {
            return;
        } else if (!(object_data->state_flags & ACTOR_LIFTED)) {
            drop_source = object_data->carrier_or_attack_target;
            drop_heading = drop_source->creature.facing;
            dropper_sprite = NODE_HEADER(drop_source)->sprite;
            object_data->movement_facing = drop_heading;
            drop_direction = FACING_DIRECTION(drop_heading);
            sprite->tile_x = dropper_sprite->tile_x + dir_step_x[drop_direction];
            sprite->tile_y = dropper_sprite->tile_y + dir_step_y[drop_direction];
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            place_dropped_item(body, motion, sprite);
            NODE_HEADER(body)->flags |= NODE_REMOVE;
            object_flags = object_flag_block.flags;
            probe_z = motion->z.w.i;
            object_flag_block.flags = object_flags | OBJECT_REMOVE_PENDING;
            motion->z.w.i = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                          probe_z);
            spawn_ground_burst_for_tile(motion);
            unlink_entity_node((ActorRecord *)object_data);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
            return;
        }
        if (dungeon_player_actor->carried_or_pushed_object == NULL) {
            NODE_MARK_REMOVE(body);
            unlink_entity_node((ActorRecord *)object_data);
            return;
        }
        break;
    case DROPPED_ITEM_IN_FLIGHT:
        move_ticks = body->step_ticks;
        if (move_ticks != 0) {
            motion->velocity_x.v = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) /
                                   move_ticks;
            motion->velocity_y.v = (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 16) /
                                   body->step_ticks;
        }
        body->step_ticks--;
        if (body->step_ticks > 0) {
            break;
        }
        hit_object = find_eligible_actor_at_tile_and_height((ActorRecord *)object_data, sprite->tile_x, sprite->tile_y,
                                                            object_data->ground_height);
        if (hit_object != NULL) {
            if ((hit_object->creature.species == MONSTER_BARONG) &&
                !(hit_object->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) &&
                (thrown_item_barong_catch != 0)) {
                hit_object->creature.property_flags |= ACTOR_EVENT_PENDING;
                *(s32 *)&hit_object->creature.carried_item = *(s32 *)body->item;
                NODE_MARK_REMOVE(body);
                unlink_entity_node((ActorRecord *)object_data);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                return;
            }
            if (dispatch_dungeon_category_action(hit_object, body->item, ITEM_ACTION_THROW_HIT, object_data) != 0) {
                NODE_MARK_REMOVE(body);
                unlink_entity_node((ActorRecord *)object_data);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                return;
            }
        }
        if (check_neighbor_tile_blocking(object_data->movement_facing, motion, sprite) != 0) {
            steps_left = object_data->travel_steps - 1;
            object_data->travel_steps = steps_left;
            if (steps_left > 0) {
                set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
                next_direction = FACING_DIRECTION(object_data->movement_facing);
                TARGET_NEXT_THROW_TILE(body, sprite, next_direction);
                break;
            }
        }
        place_dropped_item(body, motion, sprite);
        NODE_MARK_REMOVE(body);
        unlink_entity_node((ActorRecord *)object_data);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        /* Landing still takes the last movement step. */
    /* fallthrough */
    default:
        break;
    }
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
}

/* Creates a dungeon object at a tile or the supplied coordinates. */
DroppedItemNode *create_carryable_item_object(void *owner, ObjectPosition *source_coords,
                                              SpriteFrameState *unused_sprite, ActorRecord *actor,
                                              DungeonItemEntry *init_data, s16 item_slot) {
    DroppedItemNode *object;
    DroppedObjectMotionBody *drop;
    ObjectPosition *coords;
    SpriteFrameState *sprite;
    DungeonItemPosition *item_positions;
    s32 packed_item;

    object = (DroppedItemNode *)alloc_list_node(NODE_ANIMATION | NODE_POSITION, &NODE_HEADER(owner)->next);
    if (object != NULL) {
        drop = &object->body;
        object->header.update_callback = update_thrown_or_dropped_item;
        coords = object->header.position;
        sprite = object->header.sprite;
        drop->carrier_or_attack_target = actor;
        if (item_slot >= 0) {
            DungeonItemPosition *item_position;
            item_positions = dungeon_ground_item_positions;
            item_position = &item_positions[item_slot];
            coords->x.w.i = tile_center(item_position->x);
            coords->y.w.i = tile_center(item_position->y);
            coords->z.w.i = item_position->height;
            drop->ground_height = item_position->ground_height;
        } else {
            coords->x.w.i = source_coords->x.w.i;
            coords->y.w.i = source_coords->y.w.i;
            coords->z.w.i = source_coords->z.w.i;
            drop->ground_height = actor->creature.ground_height;
        }
        register_node(&object->header, project_sprite_chain);
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->depth_bias = 2;
        sprite->source = get_item_sprite_source(init_data);
        drop->source_position = NODE_HEADER(actor)->position;
        drop->source_sprite = NODE_HEADER(actor)->sprite;
        packed_item = *(s32 *)init_data;
        drop->item = &drop->item_copy;
        drop->species = MONSTER_NON_CREATURE;
        *(s32 *)&drop->item_copy = packed_item;
        insert_node_before_primary_actor(&object->header);
        create_tracked_effect(&object->header, TRACKED_SHADOW_STANDARD, NULL, NULL);
    }
    return object;
}

/* Sets ITEM_NAME_UNKNOWN and bitmap bits for items without ITEM_NAME_ALWAYS_KNOWN in selected item categories. */
void mark_category_items(s32 group_bit) {
    s32 group;
    s32 item;
    ItemCategory *category;

    for (group = 0; group < ITEM_MARK_GROUP_COUNT; group++) {
        category = &item_category_groups[group];
        if ((category->flags >> group_bit) & 1) {
            for (item = 0; item < category->count; item++) {
                if (!(category->records.full[item].flags & ITEM_NAME_ALWAYS_KNOWN)) {
                    category->records.full[item].flags |= ITEM_NAME_UNKNOWN;
                    GAME_STATE->item_mark_bits[group * 8 + item / 8] |= 1 << (item & 7);
                }
            }
        }
    }
}
/* Clear the saved data key for this kind and subtype, if present, and mark the catalogue entry as known. */
void unmark_selected_item(void *selection) {
    u8 *key = selection;

    item_clear_recorded_category_pair(key[1], key[0]);
    (item_category_groups[key[1]].records.full)[key[0]].flags &= ~ITEM_NAME_UNKNOWN;
}

/* Saves in item_mark_bits which items of the kinds up to eggs are still unidentified (ITEM_NAME_UNKNOWN), one bit per
 * item. */
void snapshot_item_flag_bitmap(u16 unused_saved_setting) {
    s32 group;
    s32 item;

    for (group = 0; group < ITEM_MARK_GROUP_COUNT; group++) {
        for (item = 0; item < item_category_groups[group].count; item++) {
            if (!(item & 7)) {
                GAME_STATE->item_mark_bits[group * 8 + item / 8] = 0;
            }
            if (item_category_groups[group].records.full[item].flags & ITEM_NAME_UNKNOWN) {
                GAME_STATE->item_mark_bits[group * 8 + item / 8] |= 1 << (item & 7);
            }
        }
    }
}

struct Node;

/* The Water Medal quest checks current_dungeon_floor when a Picket spawns. */
#define WATER_MEDAL_FLOOR 0x19 /* Allow the first eligible story Picket to carry the medal on this floor */

/* Picks what a new monster carries: the Water Medal for a Picket on floor 25 in that quest, or sometimes a Healing
 * Herb off the floor. */
s32 choose_water_medal_or_take_healing_herb(ActorRecord *actor) {
    s32 carried_item;
    s32 index;
    DungeonItemEntry *base;
    DungeonItemEntry *entry;
    u8 kind;

    carried_item = 0;
    if (actor->creature.species == MONSTER_PICKET) {
        if (pickup_event_latch == 0) {
            pickup_event_latch = 1;
            if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY) {
                if (current_dungeon_floor == WATER_MEDAL_FLOOR) {
                    if (test_resident_bit(F_wata_talk) != 0) {
                        if (test_resident_bit(Fp_pool_open) == 0) {
                            if (player_has_item(ITEM_KIND_TOWN_ITEM, ITEM_WATER_MEDAL) == 0) {
                                /* BYTES: A scalar update changes the subtype store. */
                                *(u8 *)&carried_item = ITEM_WATER_MEDAL;
                                /* BYTES: A scalar update changes the kind store. */
                                *((u8 *)&carried_item + 1) = ITEM_KIND_TOWN_ITEM;
                                NODE_HEADER(actor)->sprite->clut = 0xC;
                            }
                        }
                    }
                }
            }
        }
    }

    if (random_pickup_enabled == 0) {
        return carried_item;
    }
    if (actor->creature.carried_item.kind != ITEM_KIND_NONE) {
        return carried_item;
    }
    if ((generate_random_value() & ITEM_PICKUP_ROLL_MASK) != 0) {
        return carried_item;
    }

    index = random_dungeon_range_16(1, 0x1F);
    base = dungeon_ground_items;
    entry = &base[index];
    kind = entry->kind;
    if (kind == ITEM_KIND_NONE) {
        return carried_item;
    }
    if (kind >= ITEM_KIND_GIFT) {
        return carried_item;
    }
    if (kind != ITEM_KIND_HERB) {
        return carried_item;
    }
    if (entry->subtype != ITEM_HEALING_HERB) {
        return carried_item;
    }
    carried_item = *(s32 *)entry;
    CLEAR_ITEM_ENTRY(entry);

    return carried_item;
}

/* The lookup reads one unsigned byte.
 * The table base is set up
 * before computing the indexed entry address. */
