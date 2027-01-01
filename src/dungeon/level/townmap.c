#include "engine/graphics/sprite_animation.h"
#include "engine/object.h"
#include "slus.h"
#include "engine/node.h"
#include "engine/window.h"
#include "town/map.h"
/* Map resource loading, linked display objects, marker updates, and building selection input.
 * Code of the town program. The copy in DUNGEON.BIN is what the build left in the last sectors of a part of that file:
 * no caller, table or load record of the dungeon was found that enters it (link/leftovers/README.md, "Old copies"). */

struct ObjectNodeHeader;
#include "dungeon/level/townmap.h"
#include "engine/cd.h"
#include "engine/script.h"
#include "shared/pad_state.h"
#include "dungeon/level.h"

/* Loads the requested map resource, then schedules resource 1 or clears the request after resource 1
   loads. */
void process_pending_resource_load(void) {
    struct SpriteBundle **sprite_bundle;

    if (town_resource_request != TOWN_LOAD_IDLE) {
        DrawSync(GPU_SYNC_WAIT);
        sprite_bundle = load_cd_resource(town_request_resource_ids[town_resource_request - 1]);
        loaded_town_sprite_bundle_slots[0] = sprite_bundle;
        if (town_resource_request == TOWN_LOAD_BASE) {
            town_resource_request = TOWN_LOAD_IDLE;
            return;
        }
        town_resource_request = TOWN_LOAD_BASE;
    }
}

/* Calls the script of a text, then runs one more opcode: wait for a button, or park. */
void write_resource_command(u8 *text, s32 command) {
    s32 address = (s32)text; /* the script holds the address byte by byte in its bytes 2 to 5 */

    town_resource_command[3] = address >> 8;
    town_resource_command[2] = address;
    town_resource_command[4] = address >> 16;
    town_resource_command[5] = address >> 24;
    town_resource_command[6] = command;
    call_script(town_resource_command);
}

/* Shows the text of one place of the town map; the script then stays parked. */
void write_town_map_resource_command(s32 entry_index) {
    write_resource_command(town_map_place_texts[entry_index], SCRIPT_OP_PARK);
}

/* Allocates and links 11 map objects with runtime slots, returning 0 when setup cannot complete. */
s32 town_map_set(u8 *entries, s32 entry_count) {
    TownMapBody *body;
    s32 count;
    ObjectNodeHeader *objects[TOWN_MAP_OBJECT_COUNT];
    WindowModel *resources[TOWN_MAP_OBJECT_COUNT];
    ObjectNodeHeader **object_cursor;
    WindowModel **resource_cursor;
    ObjectNodeHeader *object;
    WindowModel *resource;
    count = 0;
    object_cursor = objects;
    resource_cursor = resources;
    while (1) {
        object = alloc_flagged_object_node(NODE_WITH_PLAIN_SPRITE);
        if (object == NULL) {
            break;
        }
        resource = find_free_pool_record();
        if (resource == NULL) {
            break;
        }
        init_unit_scale_record(resource, NULL);
        *object_cursor++ = object;
        *resource_cursor++ = resource;
        count++;
        if (count >= TOWN_MAP_OBJECT_COUNT) {
            break;
        }
    }

    if (count < TOWN_MAP_OBJECT_COUNT) {
        if (object_cursor != objects) {
            do {
                --object_cursor;
                unlink_active_node(*object_cursor);
                push_node_onto_free_list(*object_cursor);
            } while (object_cursor != objects);
            ++object_cursor;
        }
        if (resource_cursor != resources) {
            do {
                --resource_cursor;
                clear_word(&(*resource_cursor)->in_use);
            } while (resource_cursor != resources);
        }
        return 0;
    }

    object_cursor = objects;
    resource_cursor = resources;
    for (count = 0; count < TOWN_MAP_OBJECT_COUNT; count++) {
        TownMapBody *linked;
        s8 slot = town_map_link_slots[count];

        if (slot == count) {
            linked = NULL;
        } else {
            linked = NODE_BODY(objects[slot]);
        }
        body = NODE_BODY(*object_cursor);
        body->selection = 0;
        body->entry_count = entry_count;
        body->lot_ids = entries;
        init_town_map_object_state(count, linked, *object_cursor++, *resource_cursor++);
    }
    town_map_status = TOWN_MAP_INPUT;
    return 1;
}

/* Sets town_map_status to 0xFF and returns one. */
s32 town_map_del(void) {
    town_map_status = TOWN_MAP_CLOSING;
    return 1;
}

/* Clears town_map_status and returns one. */
s32 clear_town_map_status(void) {
    town_map_status = TOWN_MAP_INPUT;
    return 1;
}

/* Sets up a map object's runtime state, mode-specific sprite, callbacks, and selection data. */
void init_town_map_object_state(s32 mode, TownMapBody *parent, ObjectNodeHeader *object, WindowModel *model) {
    TownMapBody *body;
    ObjectPosition *transform;
    SpriteFrameState *display;
    WindowModel *parent_model;
    const WindowParameters **mode_table;
    const WindowParameters *mode_entry;

    object->update_callback = run_map_object_callback;
    register_node(object, draw_linked_sprite_nodes);
    transform = object->position;
    display = object->sprite;

    body = NODE_BODY(object);
    parent_model = NULL;
    if (parent != NULL) {
        parent_model = parent->draw.render.model;
    }
    init_unit_scale_record(model, parent_model);
    mode_table = town_map_window_parameters;
    body->draw.render.model = model;
    model->ordering_depth = 2;
    body->draw.render.image = NULL;
    body->type_id = mode;
    mode_entry = mode_table[mode];
    if (mode_entry != NULL) {
        body->draw.render.draw_callback = draw_window_rects;
        copy_window_params(NODE_BODY(object), mode_entry);
    } else {
        body->draw.render.draw_callback = NULL;
    }
    body->unk_60 = 0;
    display->color.word = COLOR_NEUTRAL;
    if (mode >= TOWN_MAP_PLAYER_MARKER && mode <= TOWN_MAP_PLACE_CURSOR) {
        select_record_entry_and_value(display, town_map_marker_sprite_source, 0);
    } else {
        display->source = NULL;
    }
    if (mode == TOWN_MAP_CONTROL) {
        transform->x.w.i = 32;
        transform->y.w.i = -32;
        transform->z.w.i = 512;
    }
    if (mode == TOWN_MAP_PLACE_CURSOR) {
        body->selection = 0;
        town_map_selection = *body->lot_ids;
    }
    body->update = update_town_map_countdown;
    body->timer = town_map_countdown_ticks[mode];
    body->next_update = town_map_next_updates[mode];
    if (mode == TOWN_MAP_PLAYER_MARKER) {
        unlink_node_if_registered(body);
    }
}

/* Calls the current map update with its node position and sprite. */
void run_map_object_callback(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    TownMapUpdate update = body->update;
    update(body, position, sprite);
}

/* On the first tick below zero, install the next map update and run it immediately. */
/* On the first tick below zero, install the next map update and run it immediately. */
void update_town_map_countdown(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    body->timer--;
    if (body->timer < 0) {
        TownMapUpdate next_callback = body->next_update;
        body->update = next_callback;
        next_callback(body, position, sprite);
    }
}

/* Subtract 256 from the map's y rotation each update. When it goes negative, clamp it to zero and install the input
 * handler. */
void lower_town_map_y_rotation_to_input_slowly(TownMapBody *body) {
    TownMapUpdate next_update;

    body->draw.render.model->rotation.vy -= 0x100;
    if (body->draw.render.model->rotation.vy < 0) {
        body->draw.render.model->rotation.vy = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_input_delay_ticks[body->type_id];
        next_update = town_map_state_values[body->type_id];
        body->timer = 22;
        body->next_update = next_update;
    }
}

/*
 * Turns the map about y back by 0x200; once negative, clamps it to zero and
 * restores indexed town-map input state.
 */
void lower_town_map_y_rotation_to_input(TownMapBody *body) {
    body->draw.render.model->rotation.vy -= ANGLE_STEP;
    if (body->draw.render.model->rotation.vy < 0) {
        body->draw.render.model->rotation.vy = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_input_delay_ticks[body->type_id];
        body->next_update = town_map_state_values[body->type_id];
    }
}

/*
 * Turns the map about x by 0x200; once positive, clamps it to zero and restores indexed
 * town-map input state.
 */
void raise_town_map_x_rotation_to_input(TownMapBody *body) {
    body->draw.render.model->rotation.vx += ANGLE_STEP;
    if (body->draw.render.model->rotation.vx > 0) {
        body->draw.render.model->rotation.vx = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_input_delay_ticks[body->type_id];
        body->next_update = town_map_state_values[body->type_id];
    }
}

/*
 * Turns the map about x back by 0x200; once negative, clamps it to zero and restores
 * indexed town-map input state.
 */
void lower_town_map_x_rotation_to_input(TownMapBody *body) {
    body->draw.render.model->rotation.vx -= ANGLE_STEP;
    if (body->draw.render.model->rotation.vx < 0) {
        body->draw.render.model->rotation.vx = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_input_delay_ticks[body->type_id];
        body->next_update = town_map_state_values[body->type_id];
    }
}

/* Handles map confirm and cancel actions, zoom changes, player marker updates, and wrapped building
   selection. */
void handle_town_map_input(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *input = &g_game_work;
    u8 *selection_ids = body->lot_ids;
    WindowModel *display_record;
    s16 type_id;

    if (town_map_status != TOWN_MAP_INPUT) {
        body->update = restore_town_map_input_state;
        return;
    }

    type_id = body->type_id;
    if (type_id == TOWN_MAP_CONTROL) {
        s32 buttons;

        body->timer--;
        if (body->timer <= 0) {
            body->timer = 0;
            if (input->controller.pressed & PAD_SECOND(PAD_UP)) {
                position->z.w.i += 16;
            }
            if (input->controller.pressed & PAD_SECOND(PAD_DOWN)) {
                position->z.w.i -= 16;
            }
            buttons = input->controller.pressed;
            if (buttons & PAD_CROSS) {
                town_map_status = TOWN_MAP_SCRIPT;
                call_script(town_map_confirm_script);
                return;
            }
            if (buttons & PAD_CIRCLE) {
                town_map_status = TOWN_MAP_SCRIPT;
                call_script(town_map_cancel_script);
                return;
            }
        } else {
            return;
        }
    } else if (type_id == TOWN_MAP_PLAYER_MARKER) {
        advance_sprite_animation_and_textures(sprite);
        display_record = body->draw.render.model;
        display_record->translation.vx = view_reference_entity.x.w.i / TILE_SIZE - 24;
        display_record = body->draw.render.model;
        display_record->translation.vy = view_reference_entity.y.w.i / TILE_SIZE - 64;
        return;
    } else if (type_id == TOWN_MAP_PLACE_CURSOR) {
        s32 selection_index_3;
        s32 selection_index_4;
        u8 selection_id;
        TownBuildingSlotRectangle *selection_positions;
        s32 buttons;

        advance_sprite_animation_and_textures(sprite);
        buttons = input->controller.pressed;
        if (buttons & (PAD_RIGHT | PAD_DOWN)) {
            body->selection++;
            if (body->selection >= body->entry_count) {
                body->selection = 0;
            }
            write_town_map_resource_command(selection_ids[body->selection]);
        } else if (buttons & (PAD_UP | PAD_LEFT)) {
            body->selection--;
            if (body->selection < 0) {
                selection_index_3 = body->entry_count - 1;
                body->selection = selection_index_3;
            }
            write_town_map_resource_command(selection_ids[body->selection]);
        }

        selection_index_4 = body->selection;
        selection_positions = town_building_slot_rectangles;
        selection_id = selection_ids[selection_index_4];
        body->draw.render.model->translation.vx = selection_positions[selection_id].x - 24;

        selection_id = selection_ids[body->selection];
        display_record = body->draw.render.model;
        display_record->translation.vy = selection_positions[selection_id].y - 64;

        selection_id = selection_ids[body->selection];
        town_map_selection = selection_id;
    }
}

/*
 * Selects the countdown callback for map status 0xFF or the input handler for status zero; leaves
 * other statuses unchanged.
 */
void restore_town_map_input_state(TownMapBody *body) {
    TownMapUpdate handler;
    u32 status = town_map_status;

    if (status == TOWN_MAP_CLOSING) {
        handler = update_town_map_countdown;
    } else if (status == TOWN_MAP_INPUT) {
        handler = handle_town_map_input;
    } else {
        return;
    }
    body->update = handler;
}

/* Frees the map's model slot, clears the node's callback and marks the node for removal. */
void release_town_map_record(TownMapBody *body) {
    int global_flags;
    clear_word(&body->draw.render.model->in_use);
    NODE_HEADER(body)->flags |= NODE_REMOVE;
    global_flags = object_flag_block.flags;
    NODE_HEADER(body)->update_callback = NULL;
    object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
}
