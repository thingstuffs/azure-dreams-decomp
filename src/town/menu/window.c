#include "shared/monster_ids.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/movement_limits.h"
#include "town/data.h"
#include "slus.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/graphics/sprite_animation.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
/* Spawn town objects from rectangles overlapping the view, check their flags and positions, and run their updates.
 * Open monster status, naming and storage windows. */
#include "slus/map_state.h"
#include "engine/message/data.h"
#include "engine/object.h"
#include "engine/message.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/fixed_vector.h"
#include "town/scene/resource_request_data.h"
#include "town/person/object_setup.h"
#include "shared/object_node.h"
#include "town/menu/window.h"
#include "slus/window_node_list_data.h"
#include "town/scene/collision.h"
#include "town/player/state_fields.h"
#include "town/scene/object_slots.h"
#include "town/person/object_slots.h"
#include "town/player/motion/target_height_and_spinning_approach.h"
#include "town/minigame/object_setup.h"
#include "town/map/object_setup.h"
#include "town/player/object_setup.h"
#include "town/player/scene_action_setup.h"
#include "town/shop/projected_sprite_setup.h"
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
#include "town/person.h"
#include "town/person/object.h"
#include "town/event.h"
#include "town/map/motion.h"
#include "town/player/motion.h"
#include "engine/node.h"
#include "shared/item_ids.h"
#include "engine/scene.h"
#include "town/shop/object.h"
#include "engine/resource.h"

/* Sets up the object to be drawn as the given lit mesh, at unit scale, unrotated and in the view's tint. */
void init_and_register_lit_mesh(TownObjectRecord *body, LitMeshSprite *mesh, s32 mesh_index) {
    mesh->scale[0] = mesh->scale[1] = mesh->scale[2] = ONE;
    mesh->clut = 0;
    mesh->flags = 0;
    mesh->tpage_abr = 0;
    mesh->color.c.r = g_game_work.view.tint.c.r;
    mesh->color.c.g = g_game_work.view.tint.c.g;
    mesh->color.c.b = g_game_work.view.tint.c.b;
    mesh->flags = 0;
    mesh->rotation[2] = 0;
    mesh->rotation[1] = 0;
    mesh->rotation[0] = 0;
    mesh->frame_entry = NULL;
    mesh->frame_index = 0;
    mesh->frame_ticks = 0;
    register_node(NODE_HEADER(body), draw_linked_lit_meshes);
    mesh->mesh_index = mesh_index;
}

/* Reset the cursor and terminate the empty rectangle list. */
TownRectangle **reset_script_rect_list(void) {
    town_script_slot_cursor = town_script_state_slots;
    town_script_state_slots[0] = NULL;
    return town_script_state_slots;
}

/* Scale the origin and dimensions by 64, then append the rectangle. */
TownRectangle **append_scaled_rect_to_script_list(s32 x, s32 y, s32 width, s32 height,
                                                  TownRectangle *rectangle) {
    if (rectangle != NULL) {
        TownRectangle **cursor = town_script_slot_cursor;

        rectangle->origin_x = (x << 16) >> 10;
        rectangle->origin_y = (y << 16) >> 10;
        rectangle->width = (width << 16) >> 10;
        rectangle->height = (height << 16) >> 10;
        *cursor = rectangle;
        cursor++;
        town_script_slot_cursor = cursor;
        *cursor = NULL;
    }
    return town_script_slot_cursor;
}

/* Create the controller that spawns town objects for the rectangles the window overlaps, then dispatch the script
 * slots and set the map extents. */
void create_town_spawn_and_camera_controller(void) {
    ObjectNodeHeader *controller =
        init_scene_object_in_buffer(NODE_WITH_PLAIN_SPRITE, &entry_builder_controller_buffer, SCENE_NODE_WORDS);
    controller->update_callback = &update_town_spawns_and_camera;
    init_player_motion_bounds(town_script_state_slots);
    update_map_world_extents();
}

/* Runs spawn_town_objects_in_view_rectangles followed by update_town_camera_and_view. */
void update_town_spawns_and_camera(void) {
    spawn_town_objects_in_view_rectangles();
    update_town_camera_and_view();
}

/* Initialize the town's resources, clear the active flags of its spawn entries and empty the overlap list. */
void reset_town_spawn_lists(void) {
    TownRectangle **rectangles = town_script_state_slots;

    init_town_resource_context(rectangles);
    clear_script_entry_statuses(rectangles);
    town_overlap_slots[0] = NULL;
}

/* Collects the rectangles that overlap the window and processes each of their spawn groups at the rectangle's
 * origin. */
void spawn_town_objects_in_view_rectangles(void) {
    SignedPair16 maximum;
    SignedPair16 minimum;
    TownSpawnEntry **group_cursor;
    s16 coord_x;
    s16 coord_y;
    TownRectangle **entry_cursor;
    TownRectangle *entry;
    u16 *window_points;

    window_points = scaled_window_quad_points;
    compute_four_point_coordinate_bounds(window_points, &maximum, &minimum);
    collect_overlapping_rectangles(&maximum, &minimum,
                                   town_script_state_slots, town_overlap_slots);
    entry_cursor = town_overlap_slots;
    if (town_overlap_slots[0] != NULL) {
        do {
            entry = *entry_cursor;
            group_cursor = entry->entry_list;
            if (group_cursor != NULL) {
                coord_x = entry->origin_x;
                coord_y = entry->origin_y;
                while (*group_cursor != NULL) {
                    spawn_eligible_town_objects(*group_cursor, window_points, coord_x, coord_y);
                    group_cursor++;
                }
            }
            entry_cursor++;
        } while (*entry_cursor != NULL);
    }
}

/* Classifies a town object: 1 if its spawn flag bit rules it out, 2 if it and its origin are outside the window,
 * else 0. With a spawn entry, TOWN_SPAWN_OUT_OF_VIEW or the place scene gives 0 instead of 2. */
s32 classify_object_by_spawn_flags_and_window(TownObjectRecord *object, ObjectPosition *position) {
    s32 result;
    s32 origin_in_view;
    TownSpawnEntry *spawn_entry;

    spawn_entry = object->spawn_entry;
    if (spawn_entry != NULL) {
        if (!(spawn_entry->flags & TOWN_SPAWN_WHILE_CLEAR)) {
            if (test_resident_bitmap_bit(spawn_entry->bitmap_bit) == 0) {
                return TOWN_BOUNDS_SPAWN_DISABLED;
            }
        } else {
            if (test_resident_bitmap_bit(spawn_entry->bitmap_bit) == 1) {
                result = TOWN_BOUNDS_SPAWN_DISABLED;
                return result;
            }
        }
        if (spawn_entry->flags & TOWN_SPAWN_OUT_OF_VIEW) {
            result = TOWN_BOUNDS_KEEP;
            return result;
        }
        if (map_runtime_state.scene_selector == SCENE_PLACE) {
            result = TOWN_BOUNDS_KEEP;
            return result;
        }
    }
    if (check_four_vector_half_turn_gaps(
            scaled_window_quad_points[0] - position->x.w.i,
            scaled_window_quad_points[1] - position->y.w.i,
            scaled_window_quad_points[OUTLINE_POINT_HALFWORDS] - position->x.w.i,
            scaled_window_quad_points[5] - position->y.w.i,
            scaled_window_quad_points[8] - position->x.w.i,
            scaled_window_quad_points[9] - position->y.w.i,
            scaled_window_quad_points[0xC] - position->x.w.i,
            scaled_window_quad_points[0xD] - position->y.w.i) == 0) {
        origin_in_view = check_four_vector_half_turn_gaps(
            scaled_window_quad_points[0] - object->origin_x,
            scaled_window_quad_points[1] - object->origin_y,
            scaled_window_quad_points[OUTLINE_POINT_HALFWORDS] - object->origin_x,
            scaled_window_quad_points[5] - object->origin_y,
            scaled_window_quad_points[8] - object->origin_x,
            scaled_window_quad_points[9] - object->origin_y,
            scaled_window_quad_points[0xC] - object->origin_x,
            scaled_window_quad_points[0xD] - object->origin_y);
        result = TOWN_BOUNDS_OUT_OF_VIEW;
        if (origin_in_view == 0) {
            return result;
        }
    }
    result = TOWN_BOUNDS_KEEP;
    return result;
}

/* Classifies a town object: 1 if its spawn flag rules it out, 2 if it and its origin are outside the window (unless
 * spawn flag 0x10 is set), else 0. */
s32 classify_town_object_by_flag_and_view(TownObjectRecord *object, ObjectPosition *position) {
    s32 result;
    s32 origin_in_view;
    TownSpawnEntry *spawn_entry;

    spawn_entry = object->spawn_entry;
    if (spawn_entry != NULL) {
        if (!(spawn_entry->flags & TOWN_SPAWN_WHILE_CLEAR)) {
            if (test_resident_bitmap_bit(spawn_entry->bitmap_bit) == 0) {
                return TOWN_BOUNDS_SPAWN_DISABLED;
            }
        } else {
            if (test_resident_bitmap_bit(spawn_entry->bitmap_bit) == 1) {
                result = TOWN_BOUNDS_SPAWN_DISABLED;
                return result;
            }
        }
        if (spawn_entry->flags & TOWN_SPAWN_OUT_OF_VIEW) {
            result = TOWN_BOUNDS_KEEP;
            return result;
        }
    }
    if (check_four_vector_half_turn_gaps(
            scaled_window_quad_points[0] - position->x.w.i, scaled_window_quad_points[1] - position->y.w.i,
            scaled_window_quad_points[OUTLINE_POINT_HALFWORDS] - position->x.w.i,
            scaled_window_quad_points[5] - position->y.w.i, scaled_window_quad_points[8] - position->x.w.i,
            scaled_window_quad_points[9] - position->y.w.i, scaled_window_quad_points[0xC] - position->x.w.i,
            scaled_window_quad_points[0xD] - position->y.w.i) == 0) {
        origin_in_view = check_four_vector_half_turn_gaps(
            scaled_window_quad_points[0] - object->origin_x, scaled_window_quad_points[1] - object->origin_y,
            scaled_window_quad_points[OUTLINE_POINT_HALFWORDS] - object->origin_x,
            scaled_window_quad_points[5] - object->origin_y, scaled_window_quad_points[8] - object->origin_x,
            scaled_window_quad_points[9] - object->origin_y, scaled_window_quad_points[0xC] - object->origin_x,
            scaled_window_quad_points[0xD] - object->origin_y);
        result = TOWN_BOUNDS_OUT_OF_VIEW;
        if (origin_in_view == 0) {
            return result;
        }
    }
    result = TOWN_BOUNDS_KEEP;
    return result;
}

/* Create an object, initialize its position and render state, and invoke its callback. */
s32 spawn_town_entry_object(TownSpawnCallback callback, s32 angle_index, s32 state_index, u8 item_slot, u8 variant,
                            u8 height_mode, s32 creation_argument, s16 coord_x, s16 coord_y, TownSpawnEntry *entry) {
    TownObjectCallback keyed_update;
    s32 saved_angle_index;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    TownObjectRecord *object_state;
    SpriteFrameState *render_data;
    u16 angle;
    TownObjectRecord *body;
    u32 color;
    SpriteFrameState *callback_render;
    s32 saved_argument;
    TownSpawnEntry *saved_entry;
    s32 saved_state_index;

    saved_angle_index = angle_index;
    saved_state_index = state_index;
    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == NULL) {
        return 0;
    }
    if (SPAWN_WORD_IS_KEY(callback.word)) {
        keyed_update = town_object_callbacks[(u16)callback.word];
        object->update_callback = keyed_update;
    }
    if (!SPAWN_WORD_IS_KEY(callback.word)) {
        /* A door of the town stores the routine itself. */
        object->update_callback = callback.routine;
    }

    if (callback.word & 1) {
        position = object->position;
        render_data = object->sprite;
    } else if (callback.word & 2) {
        position = object->position;
        render_data = object->sprite;
    } else if (callback.word & 4) {
        position = object->position;
        render_data = object->sprite;
    } else {
        position = object->position;
        render_data = object->sprite;
    }

    position->x.w.i = coord_x;
    object_state = NODE_BODY(object);
    position->y.w.i = coord_y;

    if (height_mode == 0) {
        position->z.w.i = -64;
    } else {
        position->z.w.i = -192;
    }
    position->z.w.i = query_ground_height(position);
    if (position != NULL) {
        color = COLOR_NEUTRAL;
    } else {
        color = COLOR_NEUTRAL;
    }
    object_state->origin_x = position->x.w.i;
    if (position != NULL) {
        if (render_data != NULL) {
            body = object_state;
        } else {
            body = object_state;
        }
    } else {
        if (render_data != NULL) {
            body = object_state;
        } else {
            body = object_state;
        }
    }
    body->origin_y = position->y.w.i;
    render_data->scale_x = render_data->scale_y = ONE;
    render_data->color.word = color;
    angle = town_facing_angles[saved_angle_index & TOWN_FACING_INDEX_MASK];
    body->state_index = saved_state_index;
    body->item_slot = item_slot;
    body->variant = variant;
    if (position != NULL) {
        if (render_data != NULL) {
            saved_argument = creation_argument;
        } else {
            saved_argument = creation_argument;
        }
    } else {
        saved_argument = creation_argument;
    }
    body->creation_argument.value = saved_argument;
    if (position != NULL) {
        if (render_data != NULL) {
            saved_entry = entry;
        } else {
            saved_entry = entry;
        }
    } else {
        saved_entry = entry;
    }
    body->shared_animation = 0;
    body->bounds_index = TOWN_BOUNDS_STANDARD;
    body->flip_inverted = 0;
    body->heading = angle;
    body->origin_heading = angle;
    body->spawn_entry = saved_entry;
    if (position != NULL) {
        if (render_data != NULL) {
            callback_render = render_data;
        } else {
            callback_render = render_data;
        }
    } else {
        callback_render = render_data;
    }
    object->update_callback(body, position, callback_render);
    return 1;
}

/* Fills town_resource_context if map_runtime_state.next_descriptor is set, then runs the callbacks of the listed
 * rectangles and starts the default script. */
void init_town_resource_context(TownRectangle **entries) {
    s16 mode;
    ScriptVariableBlock *variables;
    ScriptController *controller;
    ObjectNodeHeader *init_object;
    TownResourceContext *context;
    TownResourceContext *resource_context;
    TownRectangle *entry;

    context = &town_resource_context;
    mode = map_runtime_state.scene_selector;
    context->bank = (mode == SCENE_PLACE);
    if (mode == SCENE_PLACE) {
        context->entry_index = map_runtime_state.map_index;
    } else {
        context->entry_index = 0;
    }
    if (map_runtime_state.next_descriptor != NULL) {
        variables = &runtime_script_state.script_data;
        controller = &runtime_script_state;
        resource_context = &town_resource_context;
        resource_context->position = variables;
        resource_context->services = &town_scene_service_callbacks;
        resource_context->links = &town_resource_links;
        resource_context->banks = town_scene_bucket_banks;
        resource_context->town_state = GAME_STATE;
        resource_context->event_flags = GAME_STATE->event_flags;
        resource_context->event_data = GAME_STATE->town_progress;
        resource_context->rectangles = town_building_slot_rectangles;
        LOADED_SCENE_IMAGE->state = resource_context;
        set_script_text_pointer(controller, LOADED_SCENE_IMAGE->script_text);
        controller->script_data.variables[SCRIPT_RESULT_SLOT] = 0;
        init_object = &window_node_list_storage.task.header;
        init_object->update_callback(NODE_BODY(init_object), 0, 0);
        reset_resource_entry(0);
        ensure_packed_resource_list(resource_context->resources);
    }
    while ((entry = *entries) != NULL) {
        if (entry->callback != NULL) {
            entry->callback();
        }
        entries++;
    }
    set_script_text_pointer(&runtime_script_state, runtime_script_state.script_data.default_script);
}

/* Clear the active flag of every spawn entry in the groups that each rectangle lists. */
void clear_script_entry_statuses(TownRectangle **entries) {
    TownSpawnEntry **group_cursor;
    TownSpawnEntry *spawn_entries;
    TownRectangle **entry_ptr;

    entry_ptr = entries;
    if (*entry_ptr != NULL) {
        do {
            group_cursor = (*entry_ptr)->entry_list;
            if ((group_cursor != NULL) && (*group_cursor != NULL)) {
                do {
                    spawn_entries = *group_cursor;
                    group_cursor += 1;
                    clear_spawn_entry_active_flags(spawn_entries);
                } while (*group_cursor != NULL);
            }
            entry_ptr++;
        } while (*entry_ptr != NULL);
    }
}

/* Clear the active byte of every spawn entry before the terminator. */
void clear_spawn_entry_active_flags(TownSpawnEntry *records) {
    if ((records->flags & TOWN_SPAWN_END_MASK) != TOWN_SPAWN_LIST_END) {
        do {
            records->active = 0;
            records++;
        } while ((records->flags & TOWN_SPAWN_END_MASK) != TOWN_SPAWN_LIST_END);
    }
}

/* Compute coordinate bounds for four points using the configured limits. */
void compute_four_point_coordinate_bounds(u16 *points, SignedPair16 *max_point, SignedPair16 *min_point) {
    s16 x;
    s16 y;
    s32 x_limit;
    s32 y_limit;
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;
    s32 i;

    max_point->x = min_point->x = points[0];
    max_point->y = min_point->y = points[1];
    if (max_point->x < 0) {
        min_point->x = 0;
        max_point->x = 0;
    }
    if (max_point->y < 0) {
        min_point->y = 0;
        max_point->y = 0;
    }
    for (i = 0; i < 4; i++) {
        x = points[i * OUTLINE_POINT_HALFWORDS];
        if (max_point->x < x) {
            max_point->x = x;
            x_limit = (TILE_SIZE << map->shiftX) - 1;
            if (x_limit < x) {
                max_point->x = x_limit;
            }
        }
        x = points[i * OUTLINE_POINT_HALFWORDS];
        if (min_point->x > x) {
            min_point->x = x;
            if (x < 0) {
                min_point->x = 0;
            }
        }
        y = points[i * OUTLINE_POINT_HALFWORDS + 1];
        if (max_point->y < y) {
            max_point->y = y;
            y_limit = (TILE_SIZE << map->shiftY) - 1;
            if (y_limit < y) {
                max_point->y = y_limit;
            }
        }
        y = points[i * OUTLINE_POINT_HALFWORDS + 1];
        if (min_point->y > y) {
            min_point->y = y;
            if (y < 0) {
                min_point->y = 0;
            }
        }
    }
}

/* Collect rectangles overlapping the query bounds into a null-terminated list. */
void collect_overlapping_rectangles(SignedPair16 *query_max, SignedPair16 *query_min, TownRectangle **entries,
                                    TownRectangle **matches) {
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
                if ((query_max->y >= top) && ((left + rect->width) >= query_min->x) &&
                    ((top + rect->height) >= query_min->y)) {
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
void rectangle_to_four_corners(TownWindowRectangle *rectangle, SignedPair16 *vertices) {
    s16 left;
    s16 right;
    s16 top;
    s16 bottom;

    left = rectangle->x + rectangle->offset_x;
    vertices[0].x = vertices[2].x = left;
    right = rectangle->width + (rectangle->x + rectangle->offset_x);
    vertices[1].x = vertices[3].x = right;
    top = rectangle->y + rectangle->offset_y;
    vertices[0].y = vertices[1].y = top;
    bottom = rectangle->height + (rectangle->y + rectangle->offset_y);
    vertices[2].y = vertices[3].y = bottom;
}

/* In each spawn group, tries the first inactive entry that its flag bit and the view allow, then skips the rest of
 * the group; marks the entry active if its object was made. */
void spawn_eligible_town_objects(TownSpawnEntry *entries, const u16 *bounds, s32 origin_x, s32 origin_y) {
    s32 test_x;
    s32 test_y;
    s16 entry_x;
    s16 entry_y;
    s32 base_y;
    s32 flags;

    base_y = origin_y;
    while (((flags = entries->flags) & TOWN_SPAWN_END_MASK) != TOWN_SPAWN_LIST_END) {
        if (entries->active == 0) {
            if (!(flags & TOWN_SPAWN_WHILE_CLEAR) ? test_resident_bitmap_bit(entries->bitmap_bit) != 0
                                                  : test_resident_bitmap_bit(entries->bitmap_bit) != 1) {
                test_x = origin_x + entries->x_offset;
                test_y = base_y + entries->y_offset;
                entry_x = test_x;
                entry_y = test_y;
                if ((check_four_vector_half_turn_gaps(
                         bounds[0] - test_x,
                         bounds[1] - test_y,
                         bounds[4] - test_x,
                         bounds[5] - test_y,
                         bounds[8] - test_x,
                         bounds[9] - test_y,
                         bounds[12] - test_x,
                         bounds[13] - test_y) != 0) ||
                    (map_runtime_state.scene_selector == SCENE_PLACE) ||
                    (entries->flags & TOWN_SPAWN_OUT_OF_VIEW)) {
                    if (spawn_town_entry_object(entries->callback, entries->facing_index, entries->state_index,
                                                entries->item_slot, entries->variant, entries->flags & TOWN_SPAWN_HIGH,
                                                entries->creation_argument.value, entry_x, entry_y, entries) != 0) {
                        entries->active = 1;
                    }
                    while (!(entries->flags & TOWN_SPAWN_END_MASK)) {
                        entries++;
                    }
                }
            }
        }
        entries++;
    }
}

/* Sets a familiar's town sprite: subtype 2 uses the shared animation, others their own sprite with a palette row
 * picked by the flags. */
void set_familiar_sprite_by_subtype_and_flags(TownObjectRecord *owner, SpriteFrameState *sprite, s32 subtype,
                                              s32 flags) {
    if (subtype == MONSTER_KEWNE) {
        struct SpriteBundle ***resource = &sprite->animation_resource;

        owner->shared_animation = 1;
        *resource = loaded_town_sprite_bundle_slots[0];
        select_sprite_entry(sprite, shared_animation_sprite_table_index, 0);
        return;
    }
    select_record_entry_and_value(sprite, town_familiar_sprite_entries[subtype], 0);
    if (flags & ACTOR_ELEMENT_WATER) {
        sprite->clut = CLUT_ROWS(4);
        return;
    }
    if (flags & ACTOR_ELEMENT_WIND) {
        sprite->clut = CLUT_ROWS(8);
        return;
    }
    sprite->clut = 0;
}

/* Cleans up an object when its state check succeeds, or dispatches its callback and updates it. */
void retire_or_run_record_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;
    void (*update)(TownObjectRecord *, TownObjectRecord *, ObjectPosition *, SpriteFrameState *);

    if (classify_town_object_by_flag_and_view(object, position) != TOWN_BOUNDS_KEEP) {
        unlink_scene_list_node(&object->collider.head);
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }
    update = object->state_callback;
    update(object, object, position, sprite);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        set_collider_flags_from_hit_sides(clamp_xy_and_stop_blocked_motion(position), object);
        if (object->item.kind == ITEM_KIND_FAMILIAR) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
}

/* Run the object's state handler; unless it is marked for removal, update its collision responses and animate a
 * familiar. */
void invoke_entity_callback_and_follow_up(TownObjectRecord *entity, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    u16 *flags = &NODE_HEADER(entity)->flags;
    TownStateHandler update;

    update = entity->state_callback;
    update(entity, entity, position, sprite);
    if (!(*flags & NODE_REMOVE)) {
        set_collider_flags_from_hit_sides(clamp_moving_object_to_bounds(position), entity);
        if (entity->item.kind == ITEM_KIND_FAMILIAR) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
}

/* Runs an item object's state and animates a familiar. If classify_town_object_by_flag_and_view finds it outside the
 * window, hides it and turns off its collision until that changes. */
void update_item_or_suspend_offscreen_collider(TownObjectRecord *object, ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    u8 saved_active;
    TownStateHandler update;

    if (classify_town_object_by_flag_and_view(object, position) == TOWN_BOUNDS_OUT_OF_VIEW) {
        unlink_node_if_registered(object);
        saved_active = object->collider.head.active;
        object->collider.head.active = 0;
        NODE_HEADER(object)->update_callback = install_state_dispatch_callback;
        object->tail.item.saved_active = saved_active;
        return;
    }

    update = object->state_callback;
    update(object, object, position, sprite);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        set_collider_flags_from_hit_sides(clamp_moving_object_to_bounds(position), object);
        if (object->item.kind == ITEM_KIND_FAMILIAR) {
            advance_sprite_animation_and_textures(sprite);
        }
    }
}

/* Reset the object handler and restore its saved byte unless the check returns two. */
void install_state_dispatch_callback(TownObjectRecord *object, ObjectPosition *position) {
    if (classify_town_object_by_flag_and_view(object, position) != TOWN_BOUNDS_OUT_OF_VIEW) {
        register_node_if_unregistered(object, project_sprite_chain);
        NODE_HEADER(object)->update_callback = &update_item_or_suspend_offscreen_collider;
        object->collider.head.active = object->tail.item.saved_active;
    }
}

/* Creates a town object for an inventory item at the given position, removes the item from the item list and returns
 * the object, or 0 on failure. */
ObjectNodeHeader *move_inventory_item_into_town_object(DungeonItemEntry *item, FixedVector3 *source_position,
                                                       s32 use_alternate) {
    ObjectNodeHeader *created;
    SpriteFrameState *render_state;
    ObjectPosition *position;
    TownObjectRecord *object;
    u8 type;

    created = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (created == NULL) {
        return NULL;
    }

    position = created->position;
    render_state = created->sprite;
    position->x.w.i = source_position->x.w.i;
    position->y.w.i = source_position->y.w.i;
    position->z.w.i = source_position->z.w.i;

    object = NODE_BODY(created);
    render_state->scale_x = render_state->scale_y = ONE;
    render_state->color.word = COLOR_NEUTRAL;
    object->creation_argument.value = 0;
    object->spawn_entry = NULL;
    object->shared_animation = 0;

    object->item.subtype = item->subtype;
    object->item.kind = item->kind;
    object->item.amount = item->amount;
    object->item.flags = item->flags;
    type = object->item.kind;

    if (type == ITEM_KIND_FAMILIAR) {
        TownSlotSnapshot *copy_table = GAME_STATE->item_monsters;
        TownSlotSnapshot *copy_src;

        copy_src = &copy_table[object->item.flags & FAMILIAR_RECORD_MASK];
        town_slot_snapshot = *copy_src;
    }

    init_scene_node_mode_4(&object->collider.head, position, &item_object_bounds);
    if (use_alternate != 0) {
        init_optional_object_state(object, position, render_state, alternate_item_object_state_handlers);
    } else {
        init_optional_object_state(object, position, render_state, item_object_state_handlers);
    }

    if (object->item.kind >= ITEM_KIND_EGG && object->item.kind <= ITEM_KIND_FAMILIAR) {
        object->collider.head.bounds = &tall_item_object_bounds;
    }
    type = object->item.kind;

    if (type == ITEM_KIND_EGG) {
        render_state->source = item_effect_descriptor;
    } else if (type == ITEM_KIND_FAMILIAR) {
        set_familiar_sprite_by_subtype_and_flags(object, render_state, object->item.subtype, town_familiar_clut_flags);
    } else {
        render_state->source = get_item_icon(
            object->item.kind, object->item.subtype);
    }

    created->update_callback = update_item_or_suspend_offscreen_collider;
    init_carried_object_and_play_music_box(object, &object->collider, position, render_state);
    del_t_item_w_ptr(item);
    return created;
}

/* Puts the targeted item's amount and its subtype word in script variables 0 and 1. */
s32 store_target_item_amount_and_subtype_word(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3) {
    runtime_script_state.script_data.variables[0] = town_target_record->item.amount;
    runtime_script_state.script_data.variables[1] = item_subtype_script_words[town_target_record->item.subtype];
    return 0;
}

// Puts the same two values in script variables 0 and 1, and the targeted town monster's name in variable 2.
s32 store_target_item_amount_subtype_word_and_name(void) {
    runtime_script_state.script_data.variables[0] = town_target_record->item.amount;
    runtime_script_state.script_data.variables[1] = item_subtype_script_words[town_target_record->item.subtype];
    runtime_script_state.script_data.variables[2] =
        (u32)GAME_STATE->town_monsters[town_target_record->item.flags & TOWN_MONSTER_RECORD_MASK].name;
    return 0;
}

/* Restores the targeted town monster's stats from its snapshot and opens its status window; returns 0. */
s32 open_monster_status_window(void) {
    TownSlotSnapshot *record_table = GAME_STATE->town_monsters;
    u32 record_index = town_target_record->item.flags & TOWN_MONSTER_RECORD_MASK;
    struct ActorRecord *actor = &town_actor_scratch;

    restore_actor_stats_from_snapshot(&actor->creature, record_table + record_index);
    monster_status_window = load_and_open_monster_status_display(actor, CACHED_STATUS_FIRST_ALLY_SLOT, 92, -104,
                                                                 512);
    return 0;
}

/* Destroys monster_status_window (remove_monster_status_object) and returns zero. */
s32 close_monster_status_window(void) {
    remove_monster_status_object(monster_status_window);
    return 0;
}

// Processes the selected town record and saves the returned result.
s32 open_target_monster_item_view(void) {
    s32 selectedRecordIndex = town_target_record->item.flags & TOWN_MONSTER_RECORD_MASK;

    active_item_view = create_item_view_for_entry(
        NULL,
        GAME_STATE->town_monsters[selectedRecordIndex].name,
        GAME_STATE->town_monster_entries[selectedRecordIndex].subtype);
    return 0;
}

/* Nonzero once the name window has asked for its removal, that is when it is closed. */
s32 get_current_high_bit_flag(void) {
    return active_item_view->flags & NODE_REMOVE;
}

/* kewn_namewin_open: Open the name window and store its handle. */
s32 kewn_namewin_open(void) {
    active_item_view = create_item_view_for_entry(NULL, GAME_STATE->town_monsters[0].name,
                                                  GAME_STATE->town_monster_entries[0].subtype);
    return 0;
}

/* kewn_namewin_close_check: Copies the entered name to the main and matching item buffers when the close flag is set. */
s32 kewn_namewin_close_check(void) {
    s32 close_flag;
    DungeonItemEntry *matched_item;

    close_flag = active_item_view->flags & NODE_REMOVE & 0xFFFF;
    if (close_flag != 0) {
        strcpy(GAME_STATE->kewne_name, GAME_STATE->town_monsters[0].name);
        matched_item = find_carried_item(MONSTER_KEWNE, ITEM_KIND_FAMILIAR);
        if (matched_item != NULL) {
            strcpy(GAME_STATE->item_monsters[matched_item->flags & FAMILIAR_RECORD_MASK].name,
                   GAME_STATE->town_monsters[0].name);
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
    return storage_window_handle->flags & NODE_REMOVE;
}

/* Sets up a town item from its own fields or a town monster entry: collider, update callback and egg, familiar or
 * item graphics. */
void init_town_object_by_mode(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    void *resource;
    u8 mode;
    u8 type;

    mode = object->state_index;
    if (mode == TOWN_ITEM_STANDARD) {
        init_scene_node_mode_4(&object->collider.head, position, &item_object_bounds);
        init_optional_object_state(object, position, sprite, item_object_state_handlers);
        object->item.subtype = object->item_slot;
        object->item.kind = object->variant;
    } else if ((s8)mode == TOWN_ITEM_NO_HANDLERS) {
        init_scene_node_mode_3(&object->collider.head, position, &item_object_bounds);
        init_optional_object_state(object, position, sprite, NULL);
        object->item.subtype = object->item_slot;
        object->item.kind = object->variant;
    } else {

        init_scene_node_mode_4(&object->collider.head, position, &item_object_bounds);
        init_optional_object_state(object, position, sprite, alternate_item_object_state_handlers);

        object->item.subtype = GAME_STATE->town_monster_entries[object->item_slot].subtype;
        object->item.kind = GAME_STATE->town_monster_entries[object->item_slot].kind;
        object->item.amount = GAME_STATE->town_monster_entries[object->item_slot].amount;
        object->item.flags = GAME_STATE->town_monster_entries[object->item_slot].flags;
        start_entity_bob(object, &object->collider, position, sprite);
    }

    if (is_in_monster_hut_map() == 0) {
        NODE_HEADER(object)->update_callback = retire_or_run_record_callback;
    } else {
        NODE_HEADER(object)->update_callback = update_item_or_suspend_offscreen_collider;
    }
    if (object->item.kind >= ITEM_KIND_EGG && object->item.kind <= ITEM_KIND_FAMILIAR) {
        object->collider.head.bounds = &tall_item_object_bounds;
    }

    type = object->item.kind;
    if (type == ITEM_KIND_EGG) {
        resource = item_effect_descriptor;
    } else if (type == ITEM_KIND_FAMILIAR) {
        GameState *game = GAME_STATE;

        set_familiar_sprite_by_subtype_and_flags(
            object, sprite, object->item.subtype,
            game->town_monsters[game->town_monster_entries[object->item_slot].flags & TOWN_MONSTER_RECORD_MASK]
                .property_flags);
        return;
    } else {
        resource = get_item_icon(object->item.kind, object->item.subtype);
    }
    sprite->source = resource;
}

/* Retires the item and marks its spawn entry inactive once its spawn flag rules it out; otherwise draws it with
 * pulsing brightness and animates a familiar. */
void update_object_pulse_brightness(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 spawn_disabled;
    s16 phase;
    s32 wave;
    s32 wave_step;
    s32 brightness;

    spawn_disabled = classify_town_object_by_flag_and_view(object, position) == TOWN_BOUNDS_SPAWN_DISABLED;
    if (classify_town_object_by_flag_and_view(object, position) == TOWN_BOUNDS_SPAWN_DISABLED) {
        TownSpawnEntry *spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }
    if (spawn_disabled == 2) {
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
    brightness = (wave_step + 0x20) * 0x30 / 64;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE) &&
        object->item.kind == ITEM_KIND_FAMILIAR) {
        advance_sprite_animation_and_textures(sprite);
    }
}

/* Initialize the entity from its table entry and invoke its callback. */
void init_pulsing_item_entity(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    GameState *game = GAME_STATE;
    s32 sync_timer;
    s32 blend_mode;
    void (*callback)(void *, void *, void *);
    void *callback_entity;
    void *callback_placement;
    SpriteFrameState *callback_sprite;
    u16 sprite_flags;
    u8 entry_type;

    NODE_HEADER(entity)->update_callback = update_object_pulse_brightness;
    entity->tail.item.rest_height = -0x200000;
    position->z.v = WORLD_UNITS(-32);
    entity->item.subtype = game->town_monster_entries[entity->item_slot].subtype;
    entry_type = game->town_monster_entries[entity->item_slot].kind;
    entity->item.kind = entry_type;
    if (entry_type == ITEM_KIND_EGG) {
        sprite->source = item_effect_descriptor;
    } else {
        set_familiar_sprite_by_subtype_and_flags(
            entity, sprite, entity->item.subtype,
            game->town_monsters[game->town_monster_entries[entity->item_slot].flags & TOWN_MONSTER_RECORD_MASK]
                .property_flags);
    }
    register_node_if_unregistered(entity, project_sprite_chain);
    blend_mode = BLEND_ADD;
    sprite->tpage_abr = blend_mode;
    sprite_flags = sprite->flags;
    sync_timer = pulsing_item_sync_timer_flag[0];
    sprite->flags = sprite_flags | (SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    if (sync_timer == 0) {
        entity->timer = scale_random_by_limit(ANGLE_FULL_TURN);
    } else {
        entity->timer = 0;
    }
    callback_entity = entity;
    callback_placement = position;
    callback_sprite = sprite;
    callback = NODE_HEADER(callback_entity)->update_callback;
    pulsing_item_sync_timer_flag[0] = 0;
    callback(callback_entity, callback_placement, callback_sprite);
}

/* Initializers selected by the low callback id in scene object records. */
TownObjectCallback town_object_callbacks[172] = {
    init_kewne_person, /* 0 */
    init_wreath_person, /* 1 */
    init_weedy_person, /* 2 */
    init_ghosh_person, /* 3 */
    init_selfi_person, /* 4 */
    init_patty_person, /* 5 */
    init_fur_person, /* 6 */
    init_mia_person, /* 7 */
    init_nico_person, /* 8 */
    init_vivian_person, /* 9 */
    init_cherrl_everyday_person, /* 10 */
    init_cherrl_nurse_person, /* 11 */
    init_pen_person, /* 12 */
    init_fon_person, /* 13 */
    init_barry_person, /* 14 */
    init_okami_person, /* 15 */
    init_barten_person, /* 16 */
    init_wotta_person, /* 17 */
    init_silver_person, /* 18 */
    init_jorda_person, /* 19 */
    init_dr_hal_person, /* 20 */
    init_tonka_person, /* 21 */
    init_hush_person, /* 22 */
    init_nadia_person, /* 23 */
    init_coppe_person, /* 24 */
    init_nicos_dad_person, /* 25 */
    init_issac_person, /* 26 */
    init_jacof_person, /* 27 */
    init_etto_person, /* 28 */
    init_romi_person, /* 29 */
    init_shin_person, /* 30 */
    init_dai_person, /* 31 */
    init_naco_person, /* 32 */
    init_chero_person, /* 33 */
    init_master_person, /* 34 */
    init_mee_person, /* 35 */
    init_kay_person, /* 36 */
    init_big_brother_km_person, /* 37 */
    init_little_brother_km_person, /* 38 */
    init_narrator_person, /* 39 */
    init_dar_person, /* 40 */
    init_aunt_person, /* 41 */
    init_uncle_person, /* 42 */
    init_grandpa_person, /* 43 */
    init_granny_person, /* 44 */
    init_bet_person, /* 45 */
    init_kikka_person, /* 46 */
    init_bunny_person, /* 47 */
    init_hunter_52_person, /* 48 */
    init_hunter_53_person, /* 49 */
    init_hunter_54_person, /* 50 */
    init_hunter_55_person, /* 51 */
    init_hunter_56_person, /* 52 */
    init_big_brother_person, /* 53 */
    init_little_brother_person, /* 54 */
    init_see_person, /* 55 */
    init_hear_person, /* 56 */
    init_nada_person, /* 57 */
    init_pop_person, /* 58 */
    init_customer_person, /* 59 */
    init_orchid_person, /* 60 */
    init_sung_person, /* 61 */
    init_ming_person, /* 62 */
    init_angel_person, /* 63 */
    init_guy_person, /* 64 */
    init_child_koh_person, /* 65 */
    init_child_nico_person, /* 66 */
    init_mother_in_bed_person, /* 67 */
    init_newborn_koh_person, /* 68 */
    init_cat_person, /* 69 */
    init_man_person, /* 70 */
    init_dancer_70_person, /* 71 */
    init_dancer_71_person, /* 72 */
    init_dancer_72_person, /* 73 */
    init_dancer_73_person, /* 74 */
    init_aunt_74_person, /* 75 */
    init_horse_75_person, /* 76 */
    init_horse_76_person, /* 77 */
    init_horse_77_person, /* 78 */
    init_horse_78_person, /* 79 */
    init_door_variant, /* 80 */
    init_person_resources, /* 81 */
    init_town_object_by_mode, /* 82 */
    init_actor_animation_and_mode_state, /* 83 */
    init_object_sprite_collider_and_handlers, /* 84 */
    init_object_resources_and_state, /* 85 */
    init_object_sprite_collider_without_handlers, /* 86 */
    select_object_state_by_mode_2, /* 87 */
    init_object_sprite_collider_without_handlers_b, /* 88 */
    noop_action_callback, /* 89 */
    init_object_sprite_collider_without_handlers_c, /* 90 */
    init_object_sprite_collider_without_handlers_d, /* 91 */
    init_object_action_with_default_data, /* 92 */
    init_transform_object, /* 93 */
    init_white_points_effect, /* 94 */
    init_spinning_lit_mesh_30, /* 95 */
    init_player_spun_object, /* 96 */
    init_effect_with_child_sprites, /* 97 */
    init_effect_with_random_angle, /* 98 */
    init_fur_with_follower_sprite, /* 99 */
    init_fur_sweeping_person, /* 100 */
    init_mia_sparkling_glasses_person, /* 101 */
    init_mia_on_floor_person, /* 102 */
    init_eye_glasses_town_item, /* 103 */
    init_patty_carrying_person, /* 104 */
    init_variant_sprite_and_collider, /* 105 */
    init_shiela_person, /* 106 */
    init_fire_ball_object, /* 107 */
    init_butler_person, /* 108 */
    init_scaled_effect_object, /* 109 */
    init_granny_pool_person, /* 110 */
    init_barry_pool_person, /* 111 */
    init_see_pool_person, /* 112 */
    init_cherrl_pool_person, /* 113 */
    init_fur_pool_person, /* 114 */
    init_hear_pool_person, /* 115 */
    init_hunter_52_pool_person, /* 116 */
    init_big_brother_km_pool_person, /* 117 */
    init_little_brother_km_pool_person, /* 118 */
    init_mia_pool_person, /* 119 */
    init_nico_pool_person, /* 120 */
    init_aunt_pool_person, /* 121 */
    init_pop_pool_person, /* 122 */
    init_big_brother_pool_person, /* 123 */
    init_patty_pool_person, /* 124 */
    init_ghosh_pool_person, /* 125 */
    init_selfi_pool_person, /* 126 */
    init_vivian_pool_person, /* 127 */
    init_girl1_pool_person, /* 128 */
    init_girl2_pool_person, /* 129 */
    init_little_brother_pool_person, /* 130 */
    init_grandpa_pool_person, /* 131 */
    init_cherrl_with_chappie_person, /* 132 */
    init_cherrl_in_bed_person, /* 133 */
    init_chappie_doll_object, /* 134 */
    init_directional_sprite_loop, /* 135 */
    init_wandering_tori, /* 136 */
    init_okami_asleep_person, /* 137 */
    noop_secondary_effect_callback, /* 138 */
    init_timed_scale_object, /* 139 */
    init_effect_object, /* 140 */
    init_bookshelf_fall_effect_object, /* 141 */
    init_emote_animation, /* 142 */
    init_pulsing_item_entity, /* 143 */
    start_random_radial_spawns, /* 144 */
    init_paired_radial_effect_spawner, /* 145 */
    init_washed_dish_effect, /* 146 */
    init_shaded_ring_prop_and_map_tiles, /* 147 */
    init_item_effect_sprite, /* 148 */
    init_animated_town_sprite, /* 149 */
    replace_active_table_callbacks, /* 150 */
    init_random_wander_object, /* 151 */
    spawn_turning_mesh_with_picture_swap, /* 152 */
    spawn_turning_mesh_with_player_push, /* 153 */
    init_actor_with_visual_child, /* 154 */
    init_semitransparent_actor_action, /* 155 */
    init_animated_town_sprite_b, /* 156 */
    init_animated_town_sprite_c, /* 157 */
    init_animated_town_sprite_d, /* 158 */
    init_semitransparent_actor_action_b, /* 159 */
    init_semitransparent_actor_action_c, /* 160 */
    init_semitransparent_actor_action_d, /* 161 */
    init_semitransparent_actor_action_e, /* 162 */
    init_default_sprite_object, /* 163 */
    init_actor_action_with_default_data, /* 164 */
    init_ground_object_without_state_callback, /* 165 */
    init_spinning_lit_mesh_14, /* 166 */
    init_lit_mesh_sprite, /* 167 */
    create_spinning_mesh_and_sprite_group, /* 168 */
    init_random_particle_effect, /* 169 */
    init_seraphim_sword_pickup_check, /* 170 */
    init_hikewne_egg_pickup_check, /* 171 */
};
