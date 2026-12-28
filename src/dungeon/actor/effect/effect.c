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
#include "dungeon/actor/action_control_dispatch_g00352.h"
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



/* Finds the nearest matching floor item in the sprite's room and writes its coordinates. */
s16 find_nearest_floor_item_in_room(SpriteFrameState *sprite, s32 filter, s16 *out_x, s16 *out_y) {
    s16 best_distance;
    s16 best_index;
    s32 i;
    s32 id;
    s32 type;
    s32 x;
    s32 y;
    s16 dx;
    s16 dy;
    s32 y_larger;
    s16 d;

    if (sprite->room_index < 0) {
        return 0;
    }
    best_distance = 0x100;
    best_index = -1;
    i = 0x3F;
    id = filter & 0xFF;
    type = (s16)filter >> 8;
    for (; i >= 0; i--) {
        if (dungeon_ground_items[i].kind == id && (type == 0 || dungeon_ground_items[i].subtype == type)) {
            x = dungeon_ground_item_positions[i].x;
            y = dungeon_ground_item_positions[i].y;
            if ((s16)find_active_rect_containing_point(x, y) == sprite->room_index) {
                dx = abs(x - sprite->tile_x);
                dy = abs(y - sprite->tile_y);
                y_larger = dx < dy;
                d = y_larger ? dy : dx;
                if (best_distance > d) {
                    best_distance = y_larger ? dy : dx;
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
    DungeonItemPosition *entry;
    DungeonItemEntry *entry_state;
    s32 entry_index;
    s32 x;
    s32 y;
    u8 entry_x;
    u8 entry_y;

    entry_index = 0;
    x = target_x;
    y = target_y;
    entry_state = dungeon_ground_items;
    entry = dungeon_ground_item_positions;
    do {
        if (entry_state->kind != 0) {
            entry_x = entry->x;
            if (entry_x == x) {
                entry_y = entry->y;
                if (entry_y == y) {
                    CLEAR_ITEM_ENTRY(entry_state);
                    update_map_cell_flags_with_item_limit(entry_x, entry_y, TILE_HAS_ITEM);
                }
            }
        }
        entry_state++;
        entry_index++;
        entry++;
    } while (entry_index < 0x40);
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

    get_offset_map_cell_value_and_flags(input_x - 1, held_y = input_y, 0, &tile_flags);
    entry_index = 0;
    if (!(tile_flags & TILE_HAS_ITEM)) {
        return -1;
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
            if (height_delta < 0x40) {
                return entry_index;
            }
        }
    }
    return -1;

}

/* No arguments: the scan reads dungeon_ground_items directly and
 * treats an entry whose second byte is zero as an empty slot, then
 * gives up after the last entry. */

/* Returns the first entry index with a zero second byte among 64 entries, or -1. */
s16 find_first_empty_floor_item_slot(void) {
    DungeonItemEntry *entry;
    s32 entry_index;

    entry_index = 0;
    entry = dungeon_ground_items;
    do {
        if (entry->kind != 0) {
            entry_index++;
            entry++;
            continue;
        }
        return entry_index;
    } while (entry_index < GROUND_ITEM_COUNT);
    return -1;
}

/* Finds a free floor spot for an item on the tile or in the two rings around it, gives its tile and floor height and
 * returns 1, else 0. */
s16 find_valid_floor_item_position(s16 x, s16 y, s16 z, s16 *out_x, s16 *out_y, s16 *out_distance) {
    u16 tile_flags;
    s16 distance;
    s32 i;
    s16 dir;

    if (get_offset_map_cell_value_and_flags(x - 1, y, 0, &tile_flags) != 0 && !(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
        distance = sample_terrain_surface_height(tile_center(x), tile_center(y), z - 0x20);
        if (distance < TERRAIN_NO_FLOOR) {
            *out_x = x;
            *out_y = y;
            *out_distance = distance;
            return 1;
        }
    }

    dir = g_dungeon_status.turn_counter & DIRECTION_MASK;
    for (i = 0; i < DIRECTION_COUNT; i++, dir = (dir + 1) & DIRECTION_MASK) {
        if (get_offset_map_cell_value_and_flags(x, y, dir, &tile_flags) != 0 && !(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
            distance = sample_terrain_surface_height(tile_center(x + dir_step_x[dir]),
                tile_center(y + dir_step_y[dir]), z - 0x20);
            if (distance < TERRAIN_NO_FLOOR) {
                *out_x = x + dir_step_x[dir];
                *out_y = y + dir_step_y[dir];
                *out_distance = distance;
                return 1;
            }
        }
    }

    dir = g_dungeon_status.turn_counter & 0xF;
    for (i = 0; i < 0x10; i++, dir = (dir + 1) & 0xF) {
        if (get_offset_map_cell_value_and_flags(x + outer_ring_dx[dir] - 1, y + outer_ring_dy[dir], 0, &tile_flags) != 0 && !(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
            distance = sample_terrain_surface_height(tile_center(x + (s16)outer_ring_dx[dir]),
                tile_center(y + (s16)outer_ring_dy[dir]), z - 0x20);
            if (distance < TERRAIN_NO_FLOOR) {
                *out_x = x + outer_ring_dx[dir];
                *out_y = y + outer_ring_dy[dir];
                *out_distance = distance;
                return 1;
            }
        }
    }
    return 0;
}

/* Updates a two-phase visual effect's size, brightness, and motion. */
void animate_item_squash_rise_and_fade(BouncingItemBody *effect, ObjectPosition *motion, SpriteFrameState *visual) {
    s16 phase;
    u16 updated_value;

    phase = effect->state;
    switch (phase) {
    case 0:
        effect->remaining = 4;
        effect->squash_step = 0;
        effect->state++;
    /* fallthrough */
    case 1:
        updated_value = ++effect->squash_step;
        visual->scale_x += rsin((updated_value << 16) >> 11);
        visual->scale_y = visual->scale_y - rsin(effect->squash_step << 5);
        effect->remaining--;
        if (effect->remaining > 0) {
            break;
        }
        effect->state++;
        break;
    case 2:
        effect->squash_step--;
        if (effect->squash_step <= 0) {
            effect->squash_step = 1;
        }
        visual->scale_x = visual->scale_x - (rsin(effect->squash_step << 5) * 2);
        visual->scale_y = visual->scale_y + (rsin(effect->squash_step << 5) * 4);
        motion->velocity_z.v -= WORLD_UNITS(2);
        updated_value = visual->color.c.b - 4;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = updated_value;
        if ((s16)visual->scale_x <= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    motion->z.v = motion->z.v + motion->velocity_z.v;
}

/* Create a dungeon descriptor centered on the given tile at the specified z coordinate. */
ObjectNodeHeader *create_rising_fading_item(s32 tile_x, s32 tile_y, s32 z, DungeonItemEntry *init_data) {
    ObjectNodeHeader *descriptor;
    BouncingItemBody *body;
    ObjectPosition *inner;

    descriptor = create_item_render_object(&scene_object_list_anchor.next, init_data, 0, 0, 0);
    if (descriptor == 0) {
        return 0;
    }
    descriptor->update_callback = &animate_item_squash_rise_and_fade;
    inner = descriptor->position;
    inner->x.w.i = tile_center(tile_x);
    inner->y.w.i = tile_center(tile_y);
    inner->z.w.i = z;
    body = NODE_BODY(descriptor);
    body->item_descriptor = *(s32 *)init_data;
    return descriptor;
}


/* Ease the thrown object toward its landing tile; on arrival record it in the floor's item table and finish. */
void move_item_to_floor_tile(ThrownItemBody *obj, ObjectPosition *pos, SpriteFrameState *sprite) {
    s32 slot;
    s32 x;
    s32 y;
    s32 z;
    u16 height;
    DungeonItemPosition *entry;
    DungeonItemPosition *tab;

    x = pos->x.v;
    pos->x.v = x +
        (((tile_center(obj->target_tile_x) << 0x10) - x) /
         obj->remaining_steps);
    y = pos->y.v;
    pos->y.v = y +
        (((tile_center(obj->target_tile_y) << 0x10) - y) /
         obj->remaining_steps);
    z = pos->z.v;
    pos->z.v = z +
        (((obj->target_height << 0x10) - z) / obj->remaining_steps);

    obj->remaining_steps--;
    if (obj->remaining_steps <= 0) {
        slot = free_entry_short();
        if (slot >= 0) {
            ((s32 *)dungeon_ground_items)[slot] = obj->item_descriptor;
            tab = dungeon_ground_item_positions;
            entry = &tab[slot];
            entry->x = obj->target_tile_x;
            entry->y = obj->target_tile_y;
            height = obj->target_height;
            entry->height = height;
            entry->ground_height = height;
            entry->sprite_source_word = sprite->source;
            set_tile_flags_or_count_occupant(obj->target_tile_x, obj->target_tile_y, TILE_HAS_ITEM);
            select_floor_entry_under_player(&reference_tile_object, (dungeon_player_actor));
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
                /* flags is in the node header just before obj. A struct that includes the header does not
                 * match, so NODE_HEADER is used. */
        NODE_MARK_REMOVE(obj);
    }
}


/* Create an object at the tile center, initialize its fields, and increment the object count. */
void * create_item_flight_to_tile(s32 tile_x, s32 tile_y, s32 height, DungeonItemEntry *payload_ptr,
                  s32 field_aa, s32 field_ac, s32 field_ae) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    ThrownItemBody *fields;
    s32 payload;

    object = create_item_render_object(&scene_object_list_anchor.next, payload_ptr, 0, 0, 0);
    if (object == 0) {
        return 0;
    }
    object->update_callback = move_item_to_floor_tile;
    position = object->position;
    position->x.w.i = tile_center(tile_x);
    position->y.w.i = tile_center(tile_y);
    position->z.w.i = height;

    fields = NODE_BODY(object);
    payload = *(s32 *)payload_ptr;
    fields->remaining_steps = 4;
    fields->target_tile_x = field_aa;
    fields->target_tile_y = field_ac;
    fields->item_descriptor = payload;
    fields->target_height = field_ae;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    return object;
}

/* Returns the sprite source of an item: a fixed one for eggs, else one looked up by kind and subtype. */
void *get_item_sprite_source(DungeonItemEntry *item_data)
{
    void *result;

    if (item_data->kind == ITEM_KIND_EGG) {

        result = item_effect_descriptor;
    } else {
        result = lookup_item_category_mapped_value(item_data->kind, item_data->subtype);
    }
    return result;
}




/* Drops an item on a free floor spot near the given tile and returns 1. With no spot or floor slot, says it is lost
 * and returns 0. */
s32 place_item_at_valid_floor_position(s16 x, s16 y, s16 z, SpritePartCommand *sprite_source, DungeonItemEntry *object_data) {
    s16 tile_x;
    s16 tile_y;
    s16 tile_value;
    void *output_start;
    void *output_cursor;
    s16 x_short;
    s16 y_short;
    s16 z_short;

    x_short = x;
    y_short = y;
    z_short = z;
    if (find_valid_floor_item_position(x_short, y_short, z_short,
                       &tile_x, &tile_y, &tile_value) != 0) {
        s16 record_index;
        DungeonItemPosition *record;

        record_index = find_first_empty_floor_item_slot();
        if (record_index >= 0) {
            if (create_item_flight_to_tile(x_short, y_short, z_short, object_data,
                              tile_x, tile_y, tile_value) == 0) {
                ((s32 *)dungeon_ground_items)[record_index] = *(s32 *)object_data;
                record = &dungeon_ground_item_positions[record_index];
                record->x = tile_x;
                record->y = tile_y;
                record->ground_height = tile_value;
                record->height = tile_value;
                record->sprite_source_word = get_item_sprite_source(object_data);
                set_tile_flags_or_count_occupant(tile_x, tile_y, TILE_HAS_ITEM);
                select_floor_entry_under_player(&reference_tile_object, dungeon_player_actor);
            }
            return 1;
        }
    }

    create_rising_fading_item(x_short, y_short, z_short, object_data);
    output_cursor = get_unused_text_buffer();
    output_start = output_cursor;
    output_cursor = append_item_name_with_value(object_data, output_cursor);
    output_cursor = expand_text_control_codes(item_lost_message, output_cursor);
    clear_byte_and_advance(output_cursor);
    display_text_with_fullwidth_adjustment(output_start);
    return 0;
}

/* Create an object and initialize its render data to neutral color and unit scale. */
void create_floor_item_renderer(void) {
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(NODE_SPRITE);
    if (object != NULL) {
        render_data = object->sprite;
        object->update_callback = 0;
        register_node(object, render_floor_items);
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_data->scale_x = render_data->scale_y = ONE;
    }
}

/* Draw visible entity sprite quads and their translucent shadows. */
s32 render_floor_items(s32 unused0, ObjectPosition *unused_position, SpriteFrameState *render_params) {
    s32 entity_index;
    SpriteQuadScratch *scratch;
    GameWork *render_state;
    GpuContext *render_ctx;
    DungeonItemPosition *entity;
    POLY_FT4 *prim;
    SpritePartTexture *sprite;
    s32 world_z, depth, angle_y_offset, sort_depth;
    s32 tex_left;
    s32 tex_right;
    s32 tex_top;
    s32 tex_bottom;
    s16 quad_left, quad_top, quad_right, quad_bottom;
    u8 offset_x_byte, offset_y_byte;
    struct { u16 a, b, c; } camera_angles;
    VECTOR shadow_scale;
    DungeonItemPosition *entities;
    MATRIX *rotation_matrix;
    MATRIX *transform;
    s32 angle_y;

    scratch = SPRITE_SCRATCH;
    entity_index = 0;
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
        if (dungeon_ground_items[entity_index].kind != 0) {
            entities = dungeon_ground_item_positions;
            entity = entities + entity_index;
            scratch->position.vx = tile_center(entity->x);
            scratch->position.vy = tile_center(entity->y);
            world_z = (u16)entity->ground_height;
            scratch->position.vz = world_z;
            sprite = entity->sprite_source_word;
            entity->height = world_z;
            depth = RotTransPers(&scratch->position, &scratch->screen_origin.word, &scratch->depth_cue,
                                 &scratch->gte_flag);
            scratch->sort_depth = depth;
            sprite_projection_matrix.t[2] = depth * 4;
            scratch->sort_depth -= 2;
            sort_depth = scratch->sort_depth;
            if ((u32)sort_depth < GPU_ORDER_DEPTH_COUNT) {
                PushMatrix();
                scratch->screen_origin.point.x -= 0xA0;
                scratch->screen_origin.point.y -= 0x78;
                scratch->angles.vx = render_params->angle_x;
                scratch->angles.vz = render_state->view.view_rotation_offset.vz + (render_params->angle_z - camera_angles.b);
                angle_y = (camera_angles.c + 0x100) & 0x1FF;
                angle_y_offset = render_params->angle_y - 0x100;
                scratch->angles.vy = angle_y + angle_y_offset;
                RotMatrix(&scratch->angles, rotation_matrix);
                CompMatrix(&sprite_projection_matrix, rotation_matrix, transform);
                SetTransMatrix(transform);
                SetRotMatrix(transform);
                for (;;) {
                    if (!(sprite->flags & SPRITE_PART_CALLBACK)) {
                        scratch->uv_u_start = sprite->u0;
                        scratch->uv_u_extent = sprite->width;
                        if (scratch->uv_u_start + scratch->uv_u_extent >= 0x100) {
                            scratch->uv_u_extent--;
                        }
                        scratch->uv_v_start = sprite->v0;
                        scratch->uv_v_extent = sprite->height;
                        if (scratch->uv_v_start + scratch->uv_v_extent >= 0x100) {
                            scratch->uv_v_extent--;
                        }
                        offset_x_byte = sprite->offset_x;
                        quad_left = (s8)offset_x_byte;
                        scratch->vertices[0].vx = scratch->vertices[2].vx = quad_left;
                        quad_right = quad_left + scratch->uv_u_extent;
                        scratch->vertices[1].vx = scratch->vertices[3].vx = quad_right;
                        offset_y_byte = sprite->offset_y;
                        quad_top = (s8)offset_y_byte;
                        scratch->vertices[0].vy = scratch->vertices[1].vy = quad_top;
                        quad_bottom = quad_top + scratch->uv_v_extent;
                        scratch->vertices[2].vy = scratch->vertices[3].vy = quad_bottom;
                        RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                            &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word, &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                            &scratch->depth_cue, &scratch->gte_flag);
                        prim->x0 = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
                        prim->y0 = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
                        prim->x1 = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
                        prim->y1 = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
                        prim->x2 = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
                        prim->y2 = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
                        prim->x3 = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
                        prim->y3 = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
                        if (SPRITE_ON_SCREEN(prim->x0, prim->y0) |
                            SPRITE_ON_SCREEN(prim->x1, prim->y1) |
                            SPRITE_ON_SCREEN(prim->x2, prim->y2) |
                            SPRITE_ON_SCREEN(prim->x3, prim->y3)) {
                            tex_right = scratch->uv_u_extent;
                            tex_left = scratch->uv_u_start;
                            tex_bottom = scratch->uv_v_extent;
                            tex_top = scratch->uv_v_start;
                            scratch->uv_u_extent = tex_right + tex_left;
                            scratch->uv_v_extent = (tex_bottom + tex_top) << 8;
                            scratch->uv_v_start <<= 8;
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u0 = scratch->uv_v_start + scratch->uv_u_start + (sprite->clut << 16);
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u1 = scratch->uv_v_start + scratch->uv_u_extent + ((s16)sprite->tpage << 16);
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u2 = scratch->uv_v_extent + scratch->uv_u_start;
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u3 = scratch->uv_v_extent + scratch->uv_u_extent;
                            if (scratch->matrix_50.m[0][0] >= 0x1800) {
                                prim->u1 = prim->u3--;
                            }
                            if (scratch->matrix_50.m[1][1] >= 0x1800) {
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
                            /* BYTES: The sprite color and command are written together. Separate members generate four byte stores. */
                            *(u32 *)&prim->r0 = render_params->color.word;
                            SetPolyFT4(prim);
                            AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
                            prim++;
                            PushMatrix();
                            shadow_scale.vz = scratch->position.vz - 4;
                            shadow_scale.vz = ((shadow_scale.vz - scratch->position.vz) << 5) + 0x1000;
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
                            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                                &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word, &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                                &scratch->depth_cue, &scratch->gte_flag);
                            prim->x0 = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
                            prim->y0 = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
                            prim->x1 = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
                            prim->y1 = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
                            prim->x2 = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
                            prim->y2 = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
                            prim->x3 = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
                            prim->y3 = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u0 = scratch->uv_v_start + scratch->uv_u_start + 0x7FC00000;
                            /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                            *(u32 *)&prim->u1 = scratch->uv_v_start + scratch->uv_u_extent + ((s16)sprite->tpage << 16);
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u2 = scratch->uv_v_extent + scratch->uv_u_start;
                            /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                            *(s16 *)&prim->u3 = scratch->uv_v_extent + scratch->uv_u_extent;
                            if (prim->x0 > prim->x3) {
                                prim->u1 = prim->u1 - 1;
                                prim->u3 = prim->u3 - 1;
                            }
                            if (prim->y0 > prim->y3) {
                                prim->v2--;
                                prim->v3--;
                            }
                            /* BYTES: The sprite color and command are written together. Separate members generate four byte stores. */
                            *(u32 *)&prim->r0 = render_params->color.word;
                            SetPolyFT4(prim);
                            prim->code = prim->code | GPU_CODE_SEMI_TRANS;
                            AddPrim(scratch->ordering_table + scratch->sort_depth, prim);
                            prim++;
                            PopMatrix();
                        }
                    }
                    if (sprite->flags < 0) {
                        break;
                    }
                    sprite++;
                }
                PopMatrix();
            }
        }
        entity_index += 1;
    } while (entity_index < 64);
    render_state->draw_buffer->packetCursor = prim;
    return 0;
}

/* Create a sprite object with the supplied position and default color and scale. */
ObjectNodeHeader *create_item_render_object(ObjectNodeHeader **list_head, DungeonItemEntry *item, s16 x, s32 y, s16 z) {
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    object = allocate_list_node(NODE_WITH_SPRITE, list_head);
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
        create_tracked_effect(object, 0, 0, 0);
    }
    return object;
}

/* Removes an entry by shifting subsequent entries down and clearing the final slot. */
void compact_item_entry_table(s32 entry_index) {
    GameState *state_2;

    for (; entry_index < 19; entry_index++) {
        GameState *state = GAME_STATE;

        state->item_list[entry_index] = state->item_list[entry_index + 1];
    }
    state_2 = GAME_STATE;

    state_2->item_list[entry_index] = 0;
}





/* Updates an object's launch, movement, collisions, and landing. */
void update_thrown_or_dropped_item(DroppedObjectMotionBody *body, register ObjectPosition *motion, SpriteFrameState *sprite) {
    DroppedObjectMotionBody *object_data;
    SVECTOR offset;
    s16 move_ticks;
    s32 travel_steps;
    s16 land_height;
    s16 drop_height;
    DungeonItemEntry *payload;
    s32 next_direction;
    s32 drop_direction;
    s32 axis_origin;
    s32 axis_target;
    s16 direction;
    u16 drop_heading;
    s16 steps_left;
    u16 launch_heading;
    ActorRecord *launch_source;
    SpriteFrameState *source_sprite;
    SpriteBundle **resource;
    DropFrameSelection *selection;
    SpriteFrameState *drop_sprite;
    ActorRecord *hit_object;
    ActorRecord *drop_source;
    s32 target_height;
    s32 height_delta;
    ActorRecord *height_source;
    s16 source_height;
    s32 dungeon_flags;
    s32 height;

    object_data = body;
    payload = object_data->item;
    if ((payload == &held_item_record) && (held_item_record.kind == 0)) {
        object_data->item = (DungeonItemEntry *)&saved_held_item_word;
    }
    switch (body->state) {
    case 0:
    {
        if (object_data->state_flags & 0x200000) {
            object_data->facing = object_data->source_actor->creature.facing;
            source_sprite = body->source_sprite;
            resource = source_sprite->animation_resource;
            selection = source_sprite->frameTable;
            if (get_sprite_attachment_offset(
                    (*resource)->parts.list.groups[selection->group_index].entries->source.commands,
                    source_sprite, &offset, 0) == 0) {
                offset.vz = -0x30;
            }
            motion->z.w.i =
                body->source_position->z.w.i + offset.vz;
            sprite->tile_x = body->source_sprite->tile_x;
            sprite->tile_y = body->source_sprite->tile_y;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            body->state++;
            launch_source = object_data->source_actor;
            travel_steps = object_data->travel_steps;
            launch_heading = launch_source->creature.facing;
            object_data->movement_facing = launch_heading;
            direction = FACING_DIRECTION(launch_heading);
            if (travel_steps != 0) {
                s16 *x_steps = dir_step_x;
                s16 *y_steps = dir_step_y;
                target_height = sample_terrain_surface_height(tile_center(sprite->tile_x
                    + (x_steps[direction] * travel_steps)), tile_center(sprite->tile_y
                    + (y_steps[direction] * travel_steps)), motion->z.w.i);
                if (target_height < TERRAIN_NO_FLOOR) {
                    height_delta = target_height - motion->z.w.i;
                } else {
                    target_height = motion->z.w.i;
                    height_delta = object_data->source_actor->creature.ground_height;
                    height_delta -= target_height;
                }
                motion->velocity_z.v = (height_delta << 0xF) / object_data->travel_steps;
            }
            sprite->tile_x += dir_step_x[direction];
            sprite->tile_y += dir_step_y[direction];
            body->step_ticks = 2;
            return;
        }
        source_sprite = body->source_sprite;
        if ((get_sprite_attachment_offset(source_sprite->source, source_sprite, &offset, 0) != 0)
            && (object_data->state_flags & 0x80000)) {
            body->carried = 1;
            motion->x.w.i =
                (body->source_position->x.w.i + offset.vx);
            motion->y.w.i =
                (body->source_position->y.w.i + offset.vy);
            source_height = body->source_position->z.w.i + offset.vz;
            height_source = primary_actor_record;
            motion->z.w.i = source_height + 8;
            object_data->ground_height = height_source->creature.ground_height;
        } else if (body->carried == 0) {
            return;
        } else if (!(object_data->state_flags & 0x80000)) {
            drop_source = object_data->source_actor;
            drop_heading = drop_source->creature.facing;
            drop_sprite = NODE_HEADER(drop_source)->sprite;
            object_data->movement_facing = drop_heading;
            drop_direction = FACING_DIRECTION(drop_heading);
            sprite->tile_x = drop_sprite->tile_x + dir_step_x[drop_direction];
            sprite->tile_y = drop_sprite->tile_y + dir_step_y[drop_direction];
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            drop_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                motion->z.w.i);
            if (drop_height > TERRAIN_NO_FLOOR) {
                drop_height = motion->z.w.i;
            }
            place_item_at_valid_floor_position(sprite->tile_x, sprite->tile_y, drop_height,
                sprite->source, body->item);
            NODE_HEADER(body)->flags |= NODE_REMOVE;
            dungeon_flags = object_flag_block.flags;
            height = motion->z.w.i;
            object_flag_block.flags = dungeon_flags | OBJECT_REMOVE_PENDING;
            motion->z.w.i = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                height);
            spawn_ground_burst_for_tile(motion);
            unlink_entity_node((ActorRecord *)object_data);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
            return;
        }
        if (((PlayerRecord *)dungeon_player_actor)->carried_or_pushed_object == 0) {
            s32 floor_flags;
            NODE_HEADER(body)->flags |= NODE_REMOVE;
            floor_flags = object_flag_block.flags;
            floor_flags |= OBJECT_REMOVE_PENDING;
            unlink_entity_node((object_flag_block.flags = floor_flags, (ActorRecord *)object_data));  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
            return;
        }
        break;
    }
    case 1:
        move_ticks = body->step_ticks;
        if (move_ticks != 0) {
            axis_target = sprite->tile_x;
            axis_origin = motion->x.w.i;
            axis_target <<= TILE_SHIFT;
            axis_origin -= TILE_SIZE / 2;
            motion->velocity_x.v = (((axis_target - axis_origin) << 0x10) / move_ticks);
            axis_target = sprite->tile_y;
            axis_origin = motion->y.w.i;
            axis_origin -= TILE_SIZE / 2;
            axis_target <<= TILE_SHIFT;
            motion->velocity_y.v = (((axis_target - axis_origin)
                << 0x10) / body->step_ticks);
        }
        body->step_ticks--;
        if (body->step_ticks > 0) {
            break;
        }
        hit_object = find_eligible_actor_at_tile_and_height((ActorRecord *)object_data, sprite->tile_x, sprite->tile_y,
            object_data->ground_height);
        if (hit_object != NULL) {
            if ((hit_object->creature.species == MONSTER_BARONG) && !(hit_object->creature.state_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY)) && (thrown_item_barong_catch != 0)) {
                hit_object->creature.property_flags |= ACTOR_EVENT_PENDING;
                *(s32 *)&hit_object->creature.carried_item = *(s32 *)body->item;
                NODE_MARK_REMOVE(body);
                unlink_entity_node((ActorRecord *)object_data);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
                g_dungeon_status.activity_counts.parts.pending_action_count--;
                return;
            }
            if (dispatch_dungeon_category_action(hit_object, body->item, 0xD, object_data) != 0) {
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
                sprite->tile_x += dir_step_x[next_direction];
                sprite->tile_y += dir_step_y[next_direction];
                body->step_ticks = 2;
                break;
            }
        }
        land_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
            motion->z.w.i);
        if (land_height > TERRAIN_NO_FLOOR) {
            land_height = motion->z.w.i;
        }
        place_item_at_valid_floor_position(sprite->tile_x, sprite->tile_y, land_height,
            sprite->source, body->item);
        NODE_MARK_REMOVE(body);
        unlink_entity_node((ActorRecord *)object_data);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    /* fallthrough */
    default:
        break;
    }
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
}







/* Creates a dungeon object at a tile or the supplied coordinates. */
DroppedItemNode *create_carryable_item_object(void *owner, ObjectPosition *source_coords, SpriteFrameState *unused_sprite,
                    ActorRecord *actor, DungeonItemEntry *init_data, s16 tile_id) {
    DroppedItemNode *object;
    DroppedObjectMotionBody *data;
    ObjectPosition *coords;
    SpriteFrameState *state;
    DungeonItemPosition *tiles;
    s32 init_value;

    object = (DroppedItemNode *)allocate_list_node(NODE_ANIMATION | NODE_POSITION, &NODE_HEADER(owner)->next);
    if (object != NULL) {
        data = &object->body;
        object->header.update_callback = update_thrown_or_dropped_item;
        coords = object->header.position;
        state = object->header.sprite;
        data->source_actor = actor;
        if (tile_id >= 0) {
            DungeonItemPosition *tile;
            tiles = dungeon_ground_item_positions;
            tile = &tiles[tile_id];
            coords->x.w.i = tile_center(tile->x);
            coords->y.w.i = tile_center(tile->y);
            coords->z.w.i = tile->height;
            data->ground_height = tile->ground_height;
        } else {
            coords->x.w.i = source_coords->x.w.i;
            coords->y.w.i = source_coords->y.w.i;
            coords->z.w.i = source_coords->z.w.i;
            data->ground_height = actor->creature.ground_height;
        }
        register_node(&object->header, project_sprite_chain);
        state->color.c.r = state->color.c.g = state->color.c.b = COLOR_NEUTRAL_LEVEL;
        state->scale_x = state->scale_y = ONE;
        state->depth_bias = 2;
        state->source = get_item_sprite_source(init_data);
        data->source_position = NODE_HEADER(actor)->position;
        data->source_sprite = NODE_HEADER(actor)->sprite;
        init_value = *(s32 *)init_data;
        data->item = &data->item_copy;
        data->species = 0xFF;
        *(s32 *)&data->item_copy = init_value;
        insert_node_before_primary_actor(&object->header);
        create_tracked_effect(&object->header, 0, 0, 0);
    }
    return object;
}

/* Sets ITEM_NAME_UNKNOWN and bitmap bits for items without ITEM_NAME_ALWAYS_KNOWN in selected item categories. */
void mark_category_items(s32 group_bit) {
    s32 group;
    s32 item;
    ItemCategory *category;

    for (group = 0; group < 0x13; group++) {
        category = &item_category_groups[group];
        if ((category->flags >> group_bit) & 1) {
            for (item = 0; item < category->count; item++) {
                if (!(category->records.full[item].flags & ITEM_NAME_ALWAYS_KNOWN)) {
                    category->records.full[item].flags |= ITEM_NAME_UNKNOWN;
                    GAME_STATE->item_mark_bits[0][group * 8 + item / 8] |= 1 << (item & 7);
                }
            }
        }
    }
}
/* Updates the selected item through item_clear_recorded_category_pair and clears its ITEM_NAME_UNKNOWN in the item category table. */
void unmark_selected_item(void *selection)
{
    u8 *key = selection;

    item_clear_recorded_category_pair(key[1], key[0]);
    (item_category_groups[key[1]].records.full)[key[0]].flags &= ~ITEM_NAME_UNKNOWN;
}

/* Saves in item_mark_bits which items of the kinds up to eggs are still unidentified (ITEM_NAME_UNKNOWN), one bit per
 * item. */
void snapshot_item_flag_bitmap(u16 unused_saved_setting)
{
    s32 group;
    s32 item;

    for (group = 0; group < 0x13; group++) {
        for (item = 0; item < item_category_groups[group].count; item++) {
            if (!(item & 7)) {
                GAME_STATE->item_mark_bits[0][group * 8 + item / 8] = 0;
            }
            if (item_category_groups[group].records.full[item].flags & ITEM_NAME_UNKNOWN) {
                GAME_STATE->item_mark_bits[0][group * 8 + item / 8] |= 1 << (item & 7);
            }
        }
    }
}

/* The outer loop advances through the
 * typed groups while the inner loop
 * scans their entries. The group count
 * is read before advancing the index. */

struct Node;

/* Picks what a new monster carries: the Water Medal for a Picket on floor 25 in that quest, or sometimes a Healing
 * Herb off the floor. */
s32 choose_water_medal_or_take_healing_herb(ActorRecord *actor)
{
    s32 result;
    s32 index;
    DungeonItemEntry *base;
    DungeonItemEntry *entry;
    u8 kind;

    result = 0;
    if (actor->creature.species == MONSTER_PICKET) {
        if (pickup_event_latch == 0) {
            pickup_event_latch = 1;
            if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY) {
                if (current_dungeon_floor == 0x19) {
                    if (test_resident_bit(F_wata_talk) != 0) {
                        if (test_resident_bit(Fp_pool_open) == 0) {
                            if (player_has_item(ITEM_KIND_TOWN_ITEM, ITEM_WATER_MEDAL) == 0) {
                                /* BYTES: A scalar update changes the subtype store. */
                                *(u8 *)&result = ITEM_WATER_MEDAL;
                                /* BYTES: A scalar update changes the kind store. */
                                *((u8 *)&result + 1) = ITEM_KIND_TOWN_ITEM;
                                NODE_HEADER(actor)->sprite->clut = 0xC;
                            }
                        }
                    }
                }
            }
        }
    }

    if (random_pickup_enabled == 0) {
        return result;
    }
    if (actor->creature.carried_item.kind != 0) {
        return result;
    }
    if ((generate_random_value() & 3) != 0) {
        return result;
    }

    index = random_dungeon_range_16(1, 0x1F);
    base = dungeon_ground_items;
    entry = &base[index];
    kind = entry->kind;
    if (kind == 0) {
        return result;
    }
    if (kind >= ITEM_KIND_GIFT) {
        return result;
    }
    if (kind != ITEM_KIND_HERB) {
        return result;
    }
    if (entry->subtype != ITEM_HEALING_HERB) {
        return result;
    }
    result = *(s32 *)entry;
    CLEAR_ITEM_ENTRY(entry);

    return result;
}

/* The lookup reads one unsigned byte.
 * The table base is set up
 * before computing the indexed entry address. */
