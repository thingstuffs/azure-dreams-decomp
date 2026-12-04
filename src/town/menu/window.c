#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/graphics/sprite_animation.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
/* Builds town display entries, checks their bounds, dispatches object updates, and opens menu windows. */
#include "slus/map_state.h"
#include "engine/message/data.h"
#include "engine/object.h"
#include "engine/message.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "town/scene/resource_request_data.h"
#include "town/person/object_setup.h"
#include "shared/object_node.h"
#include "town/menu/window.h"
#include "town/player/state_fields.h"
#include "town/scene/object_slots.h"
#include "town/person/object_slots.h"
#include "town/player/target_motion_g00547.h"
#include "town/minigame/object_setup.h"
#include "town/map/object_setup.h"
#include "town/player/object_setup.h"
#include "town/event/object_setup.h"
#include "town/menu/object_setup.h"
#include "town/scene/object.h"
#include "town/scene/effect.h"
#include "town/scene/resource.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "town/shop/item_lookup.h"
#include "town/person/position.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/player.h"
#include "town/menu.h"
#include "town/menu/object.h"
#include "town/event/state.h"
#include "town/map/effect.h"
#include "town/map/object.h"
#include "town/shop/position.h"
#include "town/map/state.h"
#include "engine/menu.h"
#include "engine/window.h"
#include "shared/town_object.h"
#include "town/map.h"
#include "slus/data.h"
#include "town/event/object.h"
#include "town/person/state.h"



/* Initializes an object with default transform and global state values. */
void initialize_sprite_defaults(void *body, SpriteFrameState *sprite, s32 mesh_index)
{
    LitMeshSprite *object = (LitMeshSprite *)sprite;

    object->scale[2] = 0x1000;
    object->scale[1] = 0x1000;
    object->scale[0] = 0x1000;
    object->clut = 0;
    object->flags = 0;
    object->tpage_abr = 0;
    object->color.c.r = g_game_work.view.tint.parts.tint_r;
    object->color.c.g = g_game_work.view.tint.parts.tint_g;
    object->color.c.b = g_game_work.view.tint.parts.tint_b;
    object->flags = 0;
    object->rotation[2] = 0;
    object->rotation[1] = 0;
    object->rotation[0] = 0;
    object->frame_entry = 0;
    object->frame_index = 0;
    object->frame_ticks = 0;
    register_node(NODE_HEADER(body), lit_mesh_renderer_address);
    object->mesh_index = mesh_index;
}

/* Reset the cursor and terminate the empty rectangle list. */
TownRectangle **reset_script_rect_list(void) {
    town_script_slot_cursor = town_script_state_slots;
    town_script_state_slots[0] = 0;
    return town_script_state_slots;
}

/* Scale the origin and dimensions by 64, then append the rectangle. */
TownRectangle **append_scaled_rect_to_script_list(s32 x, s32 y, s32 width, s32 height,
                                                TownRectangle *rectangle)
{
    if (rectangle != NULL) {
        TownRectangle **cursor = town_script_slot_cursor;

        rectangle->origin_x = (s32)((u32)x << 16) >> 10;
        rectangle->origin_y = (s32)((u32)y << 16) >> 10;
        rectangle->width = (s32)((u32)width << 16) >> 10;
        rectangle->height = (s32)((u32)height << 16) >> 10;
        *cursor = rectangle;
        cursor++;
        town_script_slot_cursor = cursor;
        *cursor = NULL;
    }
    return town_script_slot_cursor;
}

/* Create a record, assign its handler, and run the remaining initialization routines. */
void create_entry_builder_controller(void) {
    ((func_8009F6D4_S_8009CE34_0 *)(initialize_scene_object_in_buffer(0x11, &entry_builder_controller_buffer, 0x49)))->unk_10 = &update_entry_builder;
    dispatch_parameterized_or_default(town_script_state_slots);
    update_map_world_extents();
}

/* Runs build_entry_list_and_process_items followed by run_dual_context_callbacks. */
void update_entry_builder(void) {
    build_entry_list_and_process_items();
    run_dual_context_callbacks();
}

/* Run both update routines on the shared state and clear the global flag. */
void update_script_entry_lists(void) {
    TownRectangle **state = town_script_state_slots;

    initialize_town_resource_context(state);
    clear_script_entry_statuses(state);
    town_overlap_slots[0] = 0;
}

/* Builds the entry list and processes each entry's items at its coordinates. */
void build_entry_list_and_process_items(void) {
    SignedPair16 maximum;
    SignedPair16 minimum;
    TownSpawnEntry **item_cursor;
    s32 coord_x;
    s32 coord_y;
    TownRectangle **entry_cursor;
    TownRectangle *entry;
    u16 *base;

    base = scaled_window_quad_points;
    compute_four_point_coordinate_bounds(base, &maximum, &minimum);
    collect_overlapping_rectangles(&maximum, &minimum,
        town_script_state_slots, town_overlap_slots);
    entry_cursor = town_overlap_slots;
    if (town_overlap_slots[0] != 0) {
        do {
            entry = *entry_cursor;
            item_cursor = entry->entry_list;
            if (item_cursor != NULL) {
                coord_x = entry->origin_x;
                coord_y = entry->origin_y;
                while (*item_cursor != 0) {
                    process_eligible_entries(*item_cursor, base, (s16)coord_x, (s16)coord_y);
                    item_cursor++;
                }
            }
            entry_cursor++;
        } while (*entry_cursor != NULL);
    }
}

/* Classify an object using its state and two positions relative to the geometry bounds. */
s32 classify_object_against_bounds(func_8009F880_S_8009CFE0_0 *object, ObjectPosition *position_data)
{
    ObjectPosition *position = position_data;
    s32 result;
    s32 one;
    s32 geometry_result;
    s32 state_result;
    TownSpawnEntry *state;

    state = object->spawn_entry;
    if (state != NULL) {
        if (!(state->flags & 1)) {
            if (test_resident_bitmap_bit(state->bitmap_bit) == 0) {
                return 1;
            }
        } else {
            state_result = test_resident_bitmap_bit(state->bitmap_bit);
            one = 1;
            if (state_result == one) {
                result = 1;
                return result;
            }
        }
        if (state->flags & 0x10) {
            result = 0;
            return result;
        }
        if (map_runtime_state.scene_selector == 12) {
            result = 0;
            return result;
        }
    }
    if (check_four_vector_half_turn_gaps(
            (s16)(scaled_window_quad_points[0] - position->x.w.i),
            (s16)(scaled_window_quad_points[1] - position->y.w.i),
            (s16)(scaled_window_quad_points[4] - position->x.w.i),
            (s16)(scaled_window_quad_points[5] - position->y.w.i),
            (s32)(s16)(scaled_window_quad_points[8] - position->x.w.i),
            (s32)(s16)(scaled_window_quad_points[9] - position->y.w.i),
            (s32)(s16)(scaled_window_quad_points[0xC] - position->x.w.i),
            (s32)(s16)(scaled_window_quad_points[0xD] - position->y.w.i)) == 0) {
        geometry_result = check_four_vector_half_turn_gaps(
            (s16)(scaled_window_quad_points[0] - object->start_x),
            (s16)(scaled_window_quad_points[1] - object->start_y),
            (s16)(scaled_window_quad_points[4] - object->start_x),
            (s16)(scaled_window_quad_points[5] - object->start_y),
            (s32)(s16)(scaled_window_quad_points[8] - object->start_x),
            (s32)(s16)(scaled_window_quad_points[9] - object->start_y),
            (s32)(s16)(scaled_window_quad_points[0xC] - object->start_x),
            (s32)(s16)(scaled_window_quad_points[0xD] - object->start_y));
        result = 2;
        if (geometry_result == 0) {
            return result;
        }
    }
    result = 0;
    return result;
}

/* Classifies a record using its attached state and two position tests. */
s32 classify_record_by_state_and_position(Rec_D_80082D58 *record, ObjectPosition *position)
{
    s32 result;
    s32 one;
    s32 geom_result;
    s32 state_result;
    TownSpawnEntry *state;

    state = record->unk_98.as_pv;
    if (state != NULL) {
        if (!(state->flags & 1)) {
            if (test_resident_bitmap_bit(state->bitmap_bit) == 0) {
                return 1;
            }
        } else {
            state_result = test_resident_bitmap_bit(state->bitmap_bit);
            one = 1;
            if (state_result == one) {
                result = 1;
                return result;
            }
        }
        if (state->flags & 0x10) {
            result = 0;
            return result;
        }
    }
    if (check_four_vector_half_turn_gaps(
        (s16)(scaled_window_quad_points[0] - position->x.w.i), (s16)(scaled_window_quad_points[1] - position->y.w.i),
        (s16)(scaled_window_quad_points[4] - position->x.w.i), (s16)(scaled_window_quad_points[5] - position->y.w.i),
        (s32)(s16)(scaled_window_quad_points[8] - position->x.w.i), (s32)(s16)(scaled_window_quad_points[9] - position->y.w.i),
        (s32)(s16)(scaled_window_quad_points[0xC] - position->x.w.i), (s32)(s16)(scaled_window_quad_points[0xD] - position->y.w.i)) == 0) {
        geom_result = check_four_vector_half_turn_gaps(
            (s16)(scaled_window_quad_points[0] - record->unk_84), (s16)(scaled_window_quad_points[1] - record->unk_86),
            (s16)(scaled_window_quad_points[4] - record->unk_84), (s16)(scaled_window_quad_points[5] - record->unk_86),
            (s32)(s16)(scaled_window_quad_points[8] - record->unk_84), (s32)(s16)(scaled_window_quad_points[9] - record->unk_86),
            (s32)(s16)(scaled_window_quad_points[0xC] - record->unk_84), (s32)(s16)(scaled_window_quad_points[0xD] - record->unk_86));
        result = 2;
        if (geom_result == 0) {
            return result;
        }
    }
    result = 0;
    return result;
}

/* Create an object, initialize its position and render state, and invoke its callback. */
s32 spawn_town_entry_object(s32 callback_id, s32 angle_index, s32 state_94, u8 state_95, u8 state_96, u8 height_mode, s32 state_48, s16 coord_x, s16 coord_z, u8 *active_flag)
{
    TownObjectCallback initializer;
    s32 saved_angle_index;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TownObjectRecord *object_state;
    SpriteFrameState *render_data;
    u16 angle;
    TownObjectRecord *state;
    u32 color;
    SpriteFrameState *callback_render;
    s32 saved_state_48;
    u8 *saved_active_flag;
    s32 saved_state_94;

    saved_angle_index = angle_index;
    saved_state_94 = state_94;
    object = allocate_list_node(0x136, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    if ((callback_id & 0xC0000000) == 0xC0000000) {
        initializer = town_object_callbacks[(u16)callback_id];
        object->update_callback = (void *)initializer;
    }
    if ((callback_id & 0xC0000000) != 0xC0000000) {
        object->update_callback = callback_id;
    }

    if (callback_id & 1) {
        position = object->position;
        render_data = object->sprite;
    }
    else if (callback_id & 2) {
        position = object->position;
        render_data = object->sprite;
    }
    else if (callback_id & 4) {
        position = object->position;
        render_data = object->sprite;
    }
    else {
        position = object->position;
        render_data = object->sprite;
    }

    position->x.w.i = coord_x;
    object_state = NODE_BODY(object);
    position->y.w.i = coord_z;

    if (height_mode == 0) {
        position->z.w.i = -0x40;
    } else {
        position->z.w.i = -0xC0;
    }
    position->z.w.i = query_lowered_transform_position(position);
    if (position != 0) {
        color = 0x808080;
    }
    else {
        color = 0x808080;
    }
    object_state->origin_x = position->x.w.i;
    if (position != 0) {
        if (render_data != 0) {
            state = object_state;
        }
        else {
            state = object_state;
        }
    } else {
        if (render_data != 0) {
            state = object_state;
        }
        else {
            state = object_state;
        }
    }
    state->origin_y = position->y.w.i;
    render_data->scale_y = 0x1000;
    render_data->scale_x = 0x1000;
    render_data->color.word = color;
    angle = town_facing_angles[saved_angle_index & 3];
    state->state_index = saved_state_94;
    state->item_slot = state_95;
    state->variant = state_96;
    if (position != 0) {
        if (render_data != 0) {
            saved_state_48 = state_48;
        }
        else {
            saved_state_48 = state_48;
        }
    } else {
        saved_state_48 = state_48;
    }
    state->creation_argument = saved_state_48;
    if (position != 0) {
        if (render_data != 0) {
            saved_active_flag = active_flag;
        }
        else {
            saved_active_flag = active_flag;
        }
    } else {
        saved_active_flag = active_flag;
    }
    state->shared_animation = 0;
    state->bounds_index = 0;
    state->flip_inverted = 0;
    state->heading = angle;
    state->origin_heading = angle;
    state->spawn_active = saved_active_flag;
    if (position != 0) {
        if (render_data != 0) {
            callback_render = render_data;
        }
        else {
            callback_render = render_data;
        }
    } else {
        callback_render = render_data;
    }
    ((TownObjectCallback)object->update_callback)(state, position, callback_render);
    return 1;
}

/* Sets up town state and runs initialization and list callbacks. */
void initialize_town_resource_context(TownRectangle **entries) {
    s16 mode;
    TownRectangle **entry_cursor;
    s32 *variables;
    ScriptController *controller;
    u8 *init_object;
    func_8009FE60_TownState *town_state;
    func_8009FE60_TownState *state;
    func_8009FE60_InitCallback init_callback;
    TownRectangleCallback entry_callback;
    TownRectangle *entry;

    entry_cursor = entries;
    town_state = &town_resource_context;
    mode = map_runtime_state.scene_selector;
    town_state->field4 = (mode == 12);
    if (mode == 12) {
        town_state->field8 = map_runtime_state.map_index;
    } else {
        town_state->field8 = 0;
    }
    if (map_runtime_state.next_descriptor != 0) {
        variables = runtime_script_state.variables;
        controller = &runtime_script_state;
        state = &town_resource_context;
        state->script_variables = variables;
        state->field20 = town_scene_service_callbacks;
        state->field24 = town_resource_links;
        state->field30 = town_scene_bucket_banks;
        state->field38 = GAME_STATE;
        state->field18 = GAME_STATE->event_flags;
        state->field40 = GAME_STATE->unk_3188;
        state->field3C = town_building_slot_rectangles;
        TOWN_SYSTEM_SCRATCH->state = (void *)state;
        set_script_text_pointer(controller, TOWN_SYSTEM_SCRATCH->payload);
        controller->variables[15] = 0;
        init_object = window_node_list_storage;
        init_callback = *(func_8009FE60_InitCallback *)(init_object + 0x10);
        init_callback(init_object + 0x20, 0, 0);
        reset_resource_entry(0);
        ensure_packed_resource_list(state->field34);
    }
    while ((entry = *entry_cursor) != 0) {
        entry_callback = entry->callback;
        if (entry_callback != 0)
            entry_callback();
        entry_cursor++;
    }
    set_script_text_pointer(&runtime_script_state, runtime_script_state.default_script);
}

/* Clear the spawn groups referenced by each rectangle. */
void clear_script_entry_statuses(TownRectangle **entries) {
    TownSpawnEntry **value_ptr;
    TownSpawnEntry *value;
    TownRectangle **entry_ptr;

    entry_ptr = entries;
    if (*entry_ptr != NULL) {
        do {
            value_ptr = (*entry_ptr)->entry_list;
            if ((value_ptr != NULL) && (*value_ptr != 0)) {
                do {
                    value = *value_ptr;
                    value_ptr += 1;
                    clear_record_status_bytes(value);
                } while (*value_ptr != 0);
            }
            entry_ptr++;
        } while (*entry_ptr != NULL);
    }
}

/* Clear the active byte of every spawn entry before the terminator. */
void clear_record_status_bytes(TownSpawnEntry *records) {
    if ((records->flags & 0xC0) != 0x80) {
        do {
            records->active = 0;
            records++;
        } while ((records->flags & 0xC0) != 0x80);
    }
}

/* Compute coordinate bounds for four points using the configured limits. */
void compute_four_point_coordinate_bounds(u16 *points, SignedPair16 *max_point, SignedPair16 *min_point) {
    s16 x;
    s16 y;
    s32 x_limit;
    s32 y_limit;
    s32 base_extent; /* BYTES: load the cell width before entering the loop. */
    GameWork *work; /* BYTES: form the work base before selecting its map. */
    MapGrid *map;
    u16 *point;

    max_point->x = min_point->x = points[0];
    max_point->y = min_point->y = points[1];
    work = &g_game_work;
    map = &work->map;
    if (max_point->x < 0) {
        min_point->x = 0;
        max_point->x = 0;
    }
    if (max_point->y < 0) {
        min_point->y = 0;
        max_point->y = 0;
    }
    base_extent = 0x40;
    point = points;
    do {
        x = (s16)point[0];
        if (max_point->x < x) {
            max_point->x = x;
            x_limit = (base_extent << map->shiftX) - 1;
            if (x_limit < x) {
                max_point->x = x_limit;
            }
        }
        x = (s16)point[0];
        if (min_point->x > x) {
            min_point->x = x;
            if (x < 0) {
                min_point->x = 0;
            }
        }
        y = (s16)point[1];
        if (max_point->y < y) {
            max_point->y = y;
            y_limit = (base_extent << map->shiftY) - 1;
            if (y_limit < y) {
                max_point->y = y_limit;
            }
        }
        y = (s16)point[1];
        if (min_point->y > y) {
            min_point->y = y;
            if (y < 0) {
                min_point->y = 0;
            }
            point += 4; /* BYTES: merging the increments creates a separate y cursor. */
        } else {
            point += 4;
        }
    } while ((long)point < (long)(points + 16)); /* BYTES: the loop compares signed addresses with slt. */
}

/* Collect rectangles overlapping the query bounds into a null-terminated list. */
void collect_overlapping_rectangles(SignedPair16 *query_max, SignedPair16 *query_min, TownRectangle **entries, TownRectangle **matches) {
    s32 top;
    s32 left;
    TownRectangle **entry_ptr;
    TownRectangle **match_ptr;
    TownRectangle *rect;

    entry_ptr = entries;
    match_ptr = matches;
    if (*entry_ptr != NULL) {
        do {
            rect = *entry_ptr;
            left = (s16)rect->origin_x + rect->x_offset;
            if (query_max->x >= left) {
                top = (s16)rect->origin_y + rect->y_offset;
                if ((query_max->y >= top) && ((left + rect->width) >= query_min->x)
                    && ((top + rect->height) >= query_min->y)) {
                    *match_ptr = rect;
                    match_ptr++;
                }
            }
            entry_ptr++;
        } while (*entry_ptr != NULL);
    }
    *match_ptr = NULL;
}

/* Builds four corner vertices from a rectangle with position offsets. */
void rectangle_to_four_corners(func_800A0284_S_8009D9E4_0 *rectangle, func_800A0284_S_8009D9E4_1 *vertices) {
    s16 left;
    s16 right;
    s16 top;
    s16 bottom;

    left = rectangle->unk_00 + rectangle->unk_04;
    vertices->unk_08 = left;
    vertices->unk_00 = left;
    right = rectangle->unk_08 + (rectangle->unk_00 + rectangle->unk_04);
    vertices->unk_0C = right;
    vertices->unk_04 = right;
    top = rectangle->unk_02 + rectangle->unk_06;
    vertices->unk_06 = top;
    vertices->unk_02 = top;
    bottom = rectangle->unk_0A + (rectangle->unk_02 + rectangle->unk_06);
    vertices->unk_0E = bottom;
    vertices->unk_0A = bottom;
}

/* Process eligible entries and mark those handled successfully as active. */
void process_eligible_entries(TownSpawnEntry *entries, void *bounds, s32 origin_x, s32 origin_y)
{
    s32 test_x;
    s32 test_y;
    s16 entry_x;
    s16 entry_y;
    s32 base_y;
    s32 base_x;
    s32 flags;

    base_x = origin_x;
    base_y = origin_y;
    while (((flags = entries->flags) & 0xC0) != 0x80) {
        if ((u8)entries->active == 0) {
            if (!(flags & 1) ? test_resident_bitmap_bit(entries->bitmap_bit) != 0 : test_resident_bitmap_bit(entries->bitmap_bit) != 1) {
                func_800A02F0_S_8009DA50_1 *bounds_view = bounds;
                test_x = base_x + entries->x_offset;
                test_y = base_y + entries->y_offset;
                entry_x = test_x;
                entry_y = test_y;
                if ((check_four_vector_half_turn_gaps(
                         (s16)(bounds_view->unk_00 - test_x),
                         (s16)(bounds_view->unk_02 - test_y),
                         (s16)(bounds_view->unk_08 - test_x),
                         (s16)(bounds_view->unk_0A - test_y),
                         (s16)(bounds_view->unk_10 - test_x),
                         (s16)(bounds_view->unk_12 - test_y),
                         (s16)(bounds_view->unk_18 - test_x),
                         (s16)(bounds_view->unk_1A - test_y)) != 0) ||
                    (map_runtime_state.scene_selector == 12) ||
                    (entries->flags & 0x10)) {
                    if (spawn_town_entry_object(entries->callback_id, entries->facing_index, entries->state_94, entries->state_95,
                            entries->variant, entries->flags & 0x20, entries->creation_argument,
                            (s16)entry_x, (s16)entry_y, &entries->active) != 0) {
                        entries->active = 1;
                    }
                    while (!(entries->flags & 0xC0)) {
                        entries++;
                    }
                }
            }
        }
        entries++;
    }
}

/* Sets the object state for the selected mode and flags. */
void set_window_sprite_for_mode(void *owner, SpriteFrameState *object, s32 mode, s32 flags) {
    if (mode == 2) {
        ((TownObjectRecord *)owner)->shared_animation = 1;
        (*(s32 *)((u8 *)object + (0x28))) = loaded_town_resource_attributes[0];
        select_sprite_entry(object, shared_animation_sprite_table_index, 0);
        return;
    }
    select_record_entry_and_value(object, window_sprites[mode], 0);
    if (flags & 2) {
        object->clut = 0x100;
        return;
    }
    if (flags & 4) {
        object->clut = 0x200;
        return;
    }
    object->clut = 0;
}

/* Cleans up an object when its state check succeeds, or dispatches its callback and updates it. */
void retire_or_run_record_callback(void *object_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    TownObjectRecord *object = object_arg;
    u8 *status_ptr;
    void (*update)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    if (classify_record_by_state_and_position(object_arg, position) != 0) {
        unlink_scene_list_node(object_arg);
        status_ptr = object->spawn_active;
        if (status_ptr != NULL) {
            *status_ptr = 0;
        }
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= 0x8000;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        return;
    }
    update = object->state_callback.as_pm;
    update(object, object, position, sprite);
    if (!(NODE_HEADER(object)->flags & 0x8000)) {
        set_state_bytes_from_flags(update_object_and_clear_status_fields(position), object_arg);
        if (object->item_kind == 0x13) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
}

typedef void TownWindowStateHandler(TownObjectRecord *, TownObjectRecord *,
                                    ObjectPosition *, SpriteFrameState *);

/* Invoke the entity callback and perform follow-up processing unless its flags suppress it. */
void invoke_entity_callback_and_follow_up(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *callback_data)
{
    u16 *flags = &NODE_HEADER(entity)->flags;
    TownWindowStateHandler *update;

    update = (TownWindowStateHandler *)entity->state_callback.as_pm;
    update(entity, entity, position, callback_data);
    if (!(*flags & 0x8000)) {
        set_state_bytes_from_flags(update_state_when_active(position), entity);
        if (entity->item_kind == 0x13) {
            advance_sprite_animation_and_textures(callback_data);
        }
    }
}

/* Dispatches an object callback or switches the object to its alternate state. */
void dispatch_object_or_switch_alternate_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 saved_state;
    TownWindowStateHandler *update;

    if (classify_record_by_state_and_position(object, position) == 2) {
        unlink_node_if_registered(object);
        saved_state = object->scene_active;
        object->scene_active = 0;
        NODE_HEADER(object)->update_callback = install_state_dispatch_callback;
        /* The alternate state saves one byte in the shared work word. */
        *(u8 *)&object->unk_AC = saved_state;
        return;
    }

    update = (TownWindowStateHandler *)object->state_callback.as_pm;
    update(object, object, position, sprite);
    if (!(NODE_HEADER(object)->flags & 0x8000)) {
        set_state_bytes_from_flags(update_state_when_active(position), object);
        if (object->item_kind == 0x13) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
}

/* Reset the object handler and restore its saved byte unless the check returns two. */
void install_state_dispatch_callback(TownObjectRecord *object, ObjectPosition *position) {
    if (classify_record_by_state_and_position(object, position) != 2) {
        register_node_if_unregistered(object, project_sprite_chain);
        NODE_HEADER(object)->update_callback = &dispatch_object_or_switch_alternate_state;
        object->scene_active = object->unk_AC;
    }
}

/* Creates an object with the supplied data, position, and callback mode. */
ObjectNodeHeader *create_selection_entry_object(DungeonItemEntry *entry, Fixed1616 source_position[3], s32 alternate_callback)
{
    ObjectNodeHeader *created;
    SpriteFrameState *render_state;
    ObjectPosition *position;
    void *object;
    u8 type;

    created = allocate_list_node(0x136, &scene_object_list_anchor.next);
    if (created == 0) {
        return 0;
    }

    position = created->position;
    render_state = created->sprite;
    position->x.w.i = source_position[0].w.i;
    position->y.w.i = source_position[1].w.i;
    position->z.w.i = source_position[2].w.i;

    object = NODE_BODY(created);
    render_state->scale_y = 0x1000;
    render_state->scale_x = 0x1000;
    render_state->color.word = 0x00808080;
    (*(s32 *)((u8 *)object + 0x48)) = 0;
    (*(s32 *)((u8 *)object + 0x98)) = 0;
    (*(u8 *)((u8 *)object + 0x93)) = 0;

    (*(u8 *)((u8 *)object + 0x4C)) = entry->subtype;
    (*(u8 *)((u8 *)object + 0x4D)) = entry->kind;
    (*(u8 *)((u8 *)object + 0x4E)) = entry->amount;
    (*(u8 *)((u8 *)object + 0x4F)) = entry->flags;
    type = (*(u8 *)((u8 *)object + 0x4D));

    if (type == 0x13) {
        TownSlotSnapshot *copy_table = GAME_STATE->item_monsters;
        TownSlotSnapshot *copy_src;

        copy_src = (TownSlotSnapshot *)((u32)((*(u8 *)((u8 *)object + 0x4F)) & 0x1F) * 84U
                              + (u8 *)copy_table);
        town_slot_snapshot = *copy_src;
    }

    init_scene_node_mode_4(object, position, item_object_bounds);
    if (alternate_callback != 0) {
        initialize_optional_object_state(object, position, render_state, alternate_item_object_state_handlers);
    } else {
        initialize_optional_object_state(object, position, render_state, item_object_state_handlers);
    }

    if ((u32)((*(u8 *)((u8 *)object + 0x4D)) - 0x12) < 2) {
        (*(void **)((u8 *)object + 0xC)) = tall_item_object_bounds;
    }
    type = (*(u8 *)((u8 *)object + 0x4D));

    if (type == 0x12) {
        render_state->source = &item_effect_descriptor;
    } else if (type == 0x13) {
        set_window_sprite_for_mode(object, render_state, (*(u8 *)((u8 *)object + 0x4C)), D_80100B0C);
    } else {
        render_state->source = lookup_item_category_mapped_value(
            (*(u8 *)((u8 *)object + 0x4D)), (*(u8 *)((u8 *)object + 0x4C)));
    }

    created->update_callback = dispatch_object_or_switch_alternate_state;
    initialize_object_and_maybe_play_sound(object, object, position, render_state);
    del_t_item_w_ptr(entry);
    return created;
}

/* Store the current record's signed value and table lookup in the script globals. */
s32 store_target_record_value_and_kind(void *unused_arg0, void *unused_arg1, void *unused_arg2, void *unused_arg3) {
    runtime_script_state.variables[0] = (s8)town_target_record->value;
    runtime_script_state.variables[1] = item_kind_script_words[town_target_record->kind];
    return 0;
}

// Populate three global slots with a signed byte, lookup value, and record pointer from the first entry.
s32 store_target_record_script_state(void) {
    runtime_script_state.variables[0] = (s8)town_target_record->value;
    runtime_script_state.variables[1] = item_kind_script_words[town_target_record->kind];
    runtime_script_state.variables[2] =
        (u32)((u8 *)0x80010AB4 +
              ((town_target_record->monster_index & 0x3F) * 0x54));
    return 0;
}

/* Initializes the shared state from the selected table entry and stores the result. */
s32 open_monster_status_window(void) {
    u8 *record_table = (u8 *)0x80010A80;
    u32 record_index = town_target_record->monster_index & 0x3F;
    struct ActorRecord *state = &town_actor_scratch;

    restore_actor_stats_from_snapshot(state, record_table + (record_index * 0x54));
    monster_status_window = load_and_open_monster_status_display(state, 1, 0x5C, -0x68, 0x200);
    return 0;
}

/* Destroys monster_status_window (destroy_monster_status_object) and returns zero. */
s32 close_monster_status_window(void) {
    destroy_monster_status_object(monster_status_window);
    return 0;
}

// Processes the selected town record and saves the returned result.
s32 create_selected_record_view(void)
{
    func_800A0C10_TownRecord *townRecords = (func_800A0C10_TownRecord *)0x80010AB4;
    s32 selectedRecordIndex = town_target_record->monster_index & 0x3F;

    active_item_view = create_item_view_for_entry(
        0,
        townRecords[selectedRecordIndex].bytes,
        ((func_800A0C10_TownPage *)0x80010000)->entries[selectedRecordIndex].value);
    return 0;
}

/* Returns flag 0x8000 from the active item-view record. */
s32 get_current_high_bit_flag(void) {
    return active_item_view->unk_1E & 0x8000;
}

/* kewn_namewin_open: Open the name window and store its handle. */
s32 kewn_namewin_open(void) {
    active_item_view = create_item_view_for_entry(0, (void *)0x80010AB4,
                                  GAME_STATE->town_monster_entries[0].subtype);
    return 0;
}

/* kewn_namewin_close_check: Copies the entered name to the main and matching item buffers when the close flag is set. */
s32 kewn_namewin_close_check(void) {
    s32 close_flag;
    DungeonItemEntry *matched_item;

    close_flag = active_item_view->unk_1E & 0x8000 & 0xFFFF;
    if (close_flag != 0) {
        strcpy(GAME_STATE->kewne_name, (void *)0x80010AB4);
        matched_item = find_item_by_kind_and_type(2, 0x13);
        if (matched_item != 0) {
            strcpy(
                   (void *)(0x80010324 +
                            ((matched_item->flags & 0x1F) * 0x54)),
                   (void *)0x80010AB4);
        }
    }
    return close_flag;
}

/* t_soukowin_open: Initialize and open the storage window, saving its handle. */
s32 t_soukowin_open(void) {
    clear_action_globals();
    storage_window_handle = open_twin_souko(0);
    return 0;
}

/* t_soukowin_close_check: Returns the storage window close flag. */
s32 t_soukowin_close_check(void) {
    return ((func_800A0D8C_S_8009E4EC_0 *)storage_window_handle)->unk_1E & 0x8000;
}

/* Sets object type fields and selects the corresponding resource. */
void initialize_town_object_by_mode(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *output)
{
    void *resource;
    u8 mode;
    u8 type;

    mode = object->state_index;
    if (mode == 0) {
        init_scene_node_mode_4(object, position, item_object_bounds);
        initialize_optional_object_state(object, position, output, item_object_state_handlers);
        object->item_subtype = object->item_slot;
        object->item_kind = object->variant;
    } else
    if ((s8)mode == -1) {
        init_scene_node_mode_3(object, position, item_object_bounds);
        initialize_optional_object_state(object, position, output, 0);
        object->item_subtype = object->item_slot;
        object->item_kind = object->variant;
    } else {
        init_scene_node_mode_4(object, position, item_object_bounds);
        initialize_optional_object_state(object, position, output, alternate_item_object_state_handlers);
        {
            u8 *type_table;

            type_table = (u8 *)0x80010000;
            object->item_subtype = type_table[object->item_slot * 4 + 0x980];
            object->item_kind = type_table[object->item_slot * 4 + 0x981];
            object->unk_4E = type_table[object->item_slot * 4 + 0x982];
            object->unk_4F = type_table[object->item_slot * 4 + 0x983];
        }
        start_entity_bob(object, object, position, output);
    }

    if (is_map_state_in_special_range() == 0) {
        NODE_HEADER(object)->update_callback = retire_or_run_record_callback;
    } else {
        NODE_HEADER(object)->update_callback = dispatch_object_or_switch_alternate_state;
    }
    if ((u32)(object->item_kind - 0x12) < 2U) {
        /* BYTES: per-callback bounds pointer slot at +0xC in TownObjectRecord. */
        *(u8 **)&object->pad_0C = tall_item_object_bounds;
    }

    type = object->item_kind;
    if (type == 0x12) {
        resource = &item_effect_descriptor;
    } else if (type == 0x13) {
        u8 *data_base = (u8 *)0x80010000;

        set_window_sprite_for_mode(
            object,
            output,
            object->item_subtype,
            *(s32 *)&data_base[
                ((data_base[object->item_slot * 4 + 0x983] & 0x3F) * 0x54)
                    + 0xA94]);
        return;
    } else {
        resource = lookup_item_category_mapped_value(object->item_kind, object->item_subtype);
    }
    output->source = resource;
}

/* Updates an object's pulse brightness and handles its completion state. */
void update_object_pulse_brightness(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *primitive) {
    s32 status_match;
    s16 phase;
    s32 wave;
    s32 wave_step;
    s32 brightness;

    status_match = classify_record_by_state_and_position(object, position) == 1;
    if (classify_record_by_state_and_position(object, position) == 1) {
        u8 *active_flag = object->spawn_active;
        if (active_flag != 0) {
            *active_flag = 0;
        }
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    if (status_match == 2) {
        unlink_node_if_registered(object);
        return;
    }
    register_node_if_unregistered(object, project_sprite_chain);
    phase = object->timer + 0x60;
    object->timer = phase;
    wave = rsin(phase);
    wave_step = wave >> 7;
    if (wave < 0) {
        wave_step = (wave + 0x7F) >> 7;
    }
    brightness = (wave_step + 0x20) * 0x30;
    if (brightness < 0) {
        brightness += 0x3F;
    }
    brightness >>= 6;
    primitive->color.c.b = (s8)brightness;
    primitive->color.c.g = (s8)brightness;
    primitive->color.c.r = (s8)brightness;
    if (!(NODE_HEADER(object)->flags & 0x8000) &&
        object->item_kind == 0x13) {
        advance_sprite_animation_and_textures(primitive);
    }
}

/* Initialize the entity from its table entry and invoke its callback. */
void init_pulsing_item_entity(TownObjectRecord *entity, ObjectPosition *placement, SpriteFrameState *state) {
    u8 *table_page = (u8 *)0x80010000;
    s32 active;
    s32 init_flags;
    TownObjectRecord *tail_entity;
    void (*callback)(void *, void *, void *);
    void *callback_entity;
    void *callback_placement;
    void *callback_state;
    u16 flags;
    u8 entry_type;

    NODE_HEADER(entity)->update_callback = update_object_pulse_brightness;
    entity->unk_A0 = 0xFFE00000;
    placement->z.v = 0xFFE00000;
    entity->item_subtype = table_page[(entity->item_slot * 4) + 0x980];
    entry_type = table_page[(entity->item_slot * 4) + 0x981];
    entity->item_kind = entry_type;
    if (entry_type == 0x12) {
        state->source = &item_effect_descriptor;
    } else {
        set_window_sprite_for_mode(entity, state, entity->item_subtype,
            ((func_800A10FC_S_8009E85C_6 *)(table_page + ((table_page[(entity->item_slot * 4)
            + 0x983] & 0x3F) * 0x54)))->unk_A94);
    }
    register_node_if_unregistered(entity, project_sprite_chain);
    init_flags = 0x20;
    state->tpage_abr = init_flags;
    flags = state->flags;
    active = pulsing_item_sync_timer_flag[0];
    state->flags = (u16)(flags | 0x1C);
    tail_entity = entity;
    if (active == 0) {
        entity->timer = scale_random_by_limit(0x1000);
    } else {
        tail_entity->timer = 0;
    }
    callback_entity = tail_entity;
    callback_placement = placement;
    callback_state = state;
    callback = NODE_HEADER(callback_entity)->update_callback;
    pulsing_item_sync_timer_flag[0] = 0;
    callback(callback_entity, callback_placement, callback_state);
}

/* Initializers selected by the low callback id in scene object records. */
extern void select_object_state_by_mode_2(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_optional_scene_state_a(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_optional_scene_state_b(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_optional_scene_state_c(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_flagged_actor_action_a(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_flagged_actor_action_b(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_flagged_actor_action_c(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_flagged_actor_action_d(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_projected_sprite_chain_a(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_projected_sprite_chain_b(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_projected_sprite_chain_c(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void init_player_spun_object(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_camera_chase_object(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void func_800C60DC(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void func_800C620C(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void init_cherrl_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void func_800C65C8(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_scene_slot_6_context(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void init_mia_person(TownObjectRecord *object, ObjectPosition *position_unused, struct SpriteFrameState *sprite_unused);
extern void func_800C83F0(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_scene_slot_11(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_scene_slot_18_context(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void init_selfi_person(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_scene_slot_11_context_variant(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_scene_slot_1(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern void initialize_scene_slot_12_context(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

TownObjectCallback town_object_callbacks[172] = {
    set_actor_flag_copy_global, /* 0 */
    init_mother_person, /* 1 */
    configure_actor_slot_5, /* 2 */
    initialize_scene_slot_6_context, /* 3 */
    init_selfi_person, /* 4 */
    init_person_slot_eight, /* 5 */
    init_fur_person, /* 6 */
    init_mia_person, /* 7 */
    initialize_scene_slot_11, /* 8 */
    initialize_scene_slot_12_context, /* 9 */
    initialize_scene_slot_thirteen, /* 10 */
    init_cherrl_person, /* 11 */
    configure_actor_slot_14, /* 12 */
    init_fon_person, /* 13 */
    configure_actor_slot_16, /* 14 */
    initialize_scene_slot_18, /* 15 */
    init_person_slot_nineteen, /* 16 */
    configure_actor_slot_20, /* 17 */
    configure_actor_slot_21_and_render_state, /* 18 */
    configure_actor_slot_22, /* 19 */
    init_librarian_person, /* 20 */
    initialize_scene_slot_24, /* 21 */
    configure_actor_slot_25_and_render_state, /* 22 */
    configure_actor_slot_26_and_render_state, /* 23 */
    initialize_scene_slot_27, /* 24 */
    configure_actor_slot_28_and_render_state, /* 25 */
    initialize_scene_slot_30, /* 26 */
    initialize_scene_slot_31, /* 27 */
    configure_actor_slot_32, /* 28 */
    init_person_slot_thirty_three, /* 29 */
    configure_actor_slot_34, /* 30 */
    init_person_slot_thirty_five, /* 31 */
    initialize_scene_slot_36, /* 32 */
    init_cellist_person, /* 33 */
    initialize_scene_slot_38, /* 34 */
    initialize_scene_slot_39, /* 35 */
    initialize_scene_slot_forty_sprite, /* 36 */
    initialize_scene_slot_41_context, /* 37 */
    initialize_scene_slot_42_context, /* 38 */
    configure_actor_slot_43, /* 39 */
    configure_actor_slot_44_and_render_state, /* 40 */
    initialize_scene_slot_45_context, /* 41 */
    initialize_scene_slot_46, /* 42 */
    initialize_scene_slot_47_context, /* 43 */
    init_granny_person, /* 44 */
    init_gambler_person, /* 45 */
    init_person_slot_fifty, /* 46 */
    init_person_slot_fifty_one, /* 47 */
    initialize_scene_slot_52_context, /* 48 */
    initialize_scene_slot_53, /* 49 */
    initialize_scene_slot_54, /* 50 */
    initialize_scene_slot_55, /* 51 */
    initialize_scene_slot_56, /* 52 */
    initialize_scene_slot_57_context, /* 53 */
    configure_actor_slot_58, /* 54 */
    initialize_scene_slot_59_context, /* 55 */
    initialize_scene_slot_60_context, /* 56 */
    init_person_slot_sixty_one, /* 57 */
    initialize_scene_slot_62_context, /* 58 */
    configure_actor_slot_63, /* 59 */
    configure_actor_slot_64_and_render_state, /* 60 */
    configure_actor_slot_65_and_render_state, /* 61 */
    configure_actor_slot_66_and_render_state, /* 62 */
    initialize_camera_chase_object, /* 63 */
    initialize_scene_slot_3, /* 64 */
    initialize_scene_slot_1, /* 65 */
    initialize_scene_slot_11_context_variant, /* 66 */
    init_person_slot_four, /* 67 */
    initialize_scene_slot_1_context, /* 68 */
    initialize_scene_slot_68, /* 69 */
    initialize_scene_slot_69, /* 70 */
    configure_actor_slot_70_and_render_state, /* 71 */
    configure_actor_slot_71_and_render_state, /* 72 */
    configure_actor_slot_72_and_render_state, /* 73 */
    configure_actor_slot_73_and_render_state, /* 74 */
    init_reaction_object_slot_clut, /* 75 */
    configure_actor_slot_75_and_copy_global, /* 76 */
    configure_actor_slot_76_and_copy_global, /* 77 */
    configure_actor_slot_77_and_copy_global, /* 78 */
    configure_actor_slot_78_and_copy_global, /* 79 */
    initialize_door_variant, /* 80 */
    initialize_person_resources, /* 81 */
    initialize_town_object_by_mode, /* 82 */
    initialize_object_resource_table, /* 83 */
    initialize_object_resource_tables, /* 84 */
    initialize_object_resources_and_state, /* 85 */
    initialize_object_state_from_selector, /* 86 */
    select_object_state_by_mode_2, /* 87 */
    initialize_optional_scene_state_a, /* 88 */
    no_op_action_callback, /* 89 */
    initialize_optional_scene_state_b, /* 90 */
    initialize_optional_scene_state_c, /* 91 */
    initialize_object_action_with_default_data, /* 92 */
    initialize_transform_object, /* 93 */
    initialize_white_points_effect, /* 94 */
    init_spinning_object_long_delay, /* 95 */
    init_player_spun_object, /* 96 */
    initialize_effect_with_child_sprites, /* 97 */
    initialize_effect_with_random_angle, /* 98 */
    init_fur_with_follower_sprite, /* 99 */
    func_800C65C8, /* 100 */
    func_800C83F0, /* 101 */
    initialize_scene_slot_ten, /* 102 */
    initialize_falling_object_sprite, /* 103 */
    initialize_variant_object, /* 104 */
    initialize_record_from_table_index, /* 105 */
    initialize_scene_slot_79, /* 106 */
    initialize_reaction_context, /* 107 */
    configure_actor_slot_80, /* 108 */
    initialize_scaled_effect_object, /* 109 */
    initialize_scene_slot_48, /* 110 */
    initialize_scene_slot_16, /* 111 */
    initialize_scene_slot_59, /* 112 */
    initialize_scene_slot_13, /* 113 */
    init_fur_pool_person, /* 114 */
    initialize_scene_slot_60, /* 115 */
    initialize_scene_slot_52, /* 116 */
    initialize_scene_slot_41, /* 117 */
    initialize_scene_slot_42, /* 118 */
    init_mia_pool_person, /* 119 */
    initialize_scene_slot_11_context, /* 120 */
    initialize_scene_slot_45, /* 121 */
    initialize_scene_slot_62, /* 122 */
    initialize_scene_slot_57, /* 123 */
    init_patty_pool_person, /* 124 */
    init_ghosh_pool_person, /* 125 */
    init_ghosh_sibling_pool_person, /* 126 */
    init_vivian_pool_person, /* 127 */
    initialize_scene_slot_83, /* 128 */
    initialize_scene_slot_84, /* 129 */
    initialize_scene_slot_58, /* 130 */
    initialize_scene_slot_47, /* 131 */
    func_800C60DC, /* 132 */
    configure_actor_mode_13, /* 133 */
    func_800C620C, /* 134 */
    init_directional_sprite_loop, /* 135 */
    init_paired_actor_motion, /* 136 */
    initialize_scene_slot_18_context, /* 137 */
    no_op_secondary_effect_callback, /* 138 */
    initialize_timed_scale_object, /* 139 */
    initialize_effect_object, /* 140 */
    initialize_unit_scale_object, /* 141 */
    initialize_emote_animation, /* 142 */
    init_pulsing_item_entity, /* 143 */
    start_random_radial_spawns, /* 144 */
    start_raised_position_pair, /* 145 */
    initialize_washed_dish_effect, /* 146 */
    initialize_randomized_velocity_object, /* 147 */
    initialize_item_effect_sprite, /* 148 */
    initialize_resource_object, /* 149 */
    replace_active_table_callbacks, /* 150 */
    init_random_wander_object, /* 151 */
    spawn_cursor_animation_object, /* 152 */
    spawn_state_position_object, /* 153 */
    initialize_actor_with_visual_child, /* 154 */
    initialize_timed_object_action, /* 155 */
    initialize_projected_sprite_chain_a, /* 156 */
    initialize_projected_sprite_chain_b, /* 157 */
    initialize_projected_sprite_chain_c, /* 158 */
    initialize_flagged_actor_action_a, /* 159 */
    initialize_flagged_actor_action_b, /* 160 */
    initialize_flagged_actor_action_c, /* 161 */
    initialize_flagged_actor_action_d, /* 162 */
    init_default_sprite_object, /* 163 */
    initialize_actor_action_with_default_data, /* 164 */
    initialize_record_with_defaults, /* 165 */
    init_spinning_object_short_delay, /* 166 */
    init_lit_mesh_sprite, /* 167 */
    create_map_particle_effect, /* 168 */
    initialize_random_particle_effect, /* 169 */
    init_trigger_action_object, /* 170 */
    init_item_flag_check_object, /* 171 */
};
