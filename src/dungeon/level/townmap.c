#include "engine/graphics/sprite_animation.h"
#include "slus.h"
#include "engine/node.h"
/* Map resource loading, linked display objects, marker updates, and building selection input. */

struct ObjectNodeHeader;
#include "dungeon/level/townmap.h"
#include "engine/cd.h"
#include "engine/script.h"
#include "shared/pad_state.h"
#include "dungeon/level.h"


/* Loads the requested map resource, then schedules resource 1 or clears the request after resource 1
   loads. */
void process_pending_resource_load(void)
{
    struct SpriteBundle **entry_result;
    s32 *catalog_entries;

    if (town_resource_request != 0) {
        DrawSync(0);
        catalog_entries = &town_resource_descriptors[15];
        entry_result = load_cd_resource(catalog_entries[town_resource_request]);
        loaded_town_resource_attributes[0] = entry_result;
        if (town_resource_request == 1) {
            town_resource_request = 0;
            return;
        }
        town_resource_request = 1;
    }
}

/*
 * Writes the value as four command bytes, stores the command opcode, and starts the town resource
 * script.
 */
void write_resource_command(s32 value, s32 command) {
    town_resource_command[3] = value >> 8;
    town_resource_command[2] = value;
    town_resource_command[4] = value >> 0x10;
    town_resource_command[5] = value >> 0x18;
    town_resource_command[6] = command;
    call_script(town_resource_command);
}

/* Calls write_resource_command with town_map_resource_ids[entry_index], 0x23. */
void write_town_map_resource_command(s32 entry_index) {
    write_resource_command(town_map_resource_ids[entry_index], 0x23);
}

/* Allocates and links 11 map objects with runtime slots, returning 0 when setup cannot complete. */
s32 town_map_set(u8 *entries, s32 entry_count) {
    s8 *link_slots;
    s32 count;
    ObjectNodeHeader *objects[11];
    WindowModel *resources[11];
    ObjectNodeHeader **object_cursor;
    WindowModel **resource_cursor;
    ObjectNodeHeader *object;
    WindowModel *resource;
    count = 0;
    object_cursor = objects;
    resource_cursor = resources;
    while (1) {
        object = allocate_flagged_object_node(0x11);
        if (object == 0) {
            break;
        }
        resource = find_free_pool_record();
        if (resource == 0) {
            break;
        }
        init_unit_scale_record(resource, 0);
        *object_cursor++ = object;
        *resource_cursor++ = resource;
        count++;
        if (count >= 11) {
            break;
        }
    }

    if (count < 11) {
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
                clear_word(&(*resource_cursor)->unk_00);
            } while (resource_cursor != resources);
        }
        return 0;
    }

    object_cursor = objects;
    resource_cursor = resources;
    count = 0;
    link_slots = town_map_link_slots;
    while (1) {
        TownMapBody *payload;
        s8 linked_slot = *(s8 *)(count + (unsigned long)link_slots);
        TownMapBody *linked_data;
        if (linked_slot == count) {
            linked_data = 0;
        } else {
            linked_data = NODE_BODY(objects[linked_slot]);
        }
        payload = NODE_BODY(*object_cursor);
        payload->selection = 0;
        payload->entry_count = entry_count;
        payload->entries = entries;
        initialize_town_map_object_state(count++, linked_data, *object_cursor++, *resource_cursor++);
        if (count >= 11) {
            town_map_status = 0;
            return 1;
        }
    }
}

/* Sets town_map_status to 0xFF and returns one. */
s32 town_map_del(void) {
    town_map_status = 0xFF;
    return 1;
}

/* Clears town_map_status and returns one. */
s32 clear_town_map_status(void) {
    town_map_status = 0;
    return 1;
}

/* Sets up a map object's runtime state, mode-specific sprite, callbacks, and selection data. */
void initialize_town_map_object_state(s32 mode, TownMapBody *parent, ObjectNodeHeader *init_context, WindowModel *target_object) {
    TownMapBody *record;
    ObjectPosition *transform;
    SpriteFrameState *display;
    WindowModel *parent_model;
    const WindowParameters **mode_table;
    const WindowParameters *mode_entry;


    init_context->update_callback = run_map_object_callback;
    register_node(init_context, town_map_tag);
    transform = init_context->position;
    display = init_context->sprite;

    record = NODE_BODY(init_context);
    parent_model = 0;
    if (parent != 0) {
        parent_model = parent->context;
    }
    init_unit_scale_record(target_object, parent_model);
    mode_table = town_map_window_parameters;
    record->context = target_object;
    target_object->ordering_depth = 2;
    record->unk_04 = 0;
    record->type_id = mode;
    mode_entry = mode_table[mode];
    if (mode_entry != 0) {
        record->window_callback = &D_80037714;
        copy_window_params(NODE_BODY(init_context), mode_entry);
    } else {
        record->window_callback = 0;
    }
    record->unk_60 = 0;
    display->color.word = 0x00808080;
    if ((u32)(mode - 9) < 2U) {
        select_record_entry_and_value(display, &town_map_marker_sprite_source, 0);
    } else {
        display->source = 0;
    }
    if (mode == 0) {
        transform->x.w.i = 0x20;
        transform->y.w.i = -0x20;
        transform->z.w.i = 0x200;
    }
    if (mode == 10) {
        record->selection = 0;
        town_map_selection = *record->entries;
    }
    record->update = advance_town_map_countdown_callback;
    record->timer = (s16)(s8)town_map_countdown_ticks[mode];
    record->next_update = town_map_next_updates[mode];
    if (mode == 9) {
        unlink_node_if_registered(record);
    }
}

/* Calls the current map update with its node position and sprite. */
void run_map_object_callback(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    TownMapUpdate update = body->update;
    update(body, position, sprite);
}

void advance_town_map_countdown_callback(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    body->timer--;
    if (body->timer < 0) {
        TownMapUpdate next_callback = body->next_update;
        body->update = next_callback;
        next_callback(body, position, sprite);
    }
}

/* Reduces the map object's field at 0x0A by 256 until zero, then installs its input handler. */
void lower_town_map_object_value_to_input(TownMapBody *body)
{
    void *next_update;

    body->context->rotation_y -= 0x100;
    if (body->context->rotation_y < 0) {
        body->context->rotation_y = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_state_ids[body->type_id];
        next_update = town_map_state_values[body->type_id];
        body->timer = 0x16;
        body->next_update = next_update;
    }
}

/*
 * Subtracts 0x200 from the inner field at offset 0x0A; once negative, clamps it to zero and
 * restores indexed town-map input state.
 */
void lower_town_map_value_to_input(TownMapBody *body) {
    body->context->rotation_y -= 0x200;
    if ((s16)body->context->rotation_y < 0) {
        body->context->rotation_y = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_state_ids[body->type_id];
        body->next_update = town_map_state_values[body->type_id];
    }
}

/*
 * Adds 0x200 to the inner field at offset 8; once positive, clamps it to zero and restores indexed
 * town-map input state.
 */
void raise_town_map_value_to_input(TownMapBody *actor) {
    WindowModel *sub = actor->context;

    sub->rotation_x += 0x200;
    if ((s16)actor->context->rotation_x > 0) {
        actor->context->rotation_x = 0;
        actor->update = handle_town_map_input;
        actor->timer = town_map_state_ids[actor->type_id];
        actor->next_update = town_map_state_values[actor->type_id];
    }
}

/*
 * Subtracts 0x200 from the inner field at offset 8; once negative, clamps it to zero and restores
 * indexed town-map input state.
 */
void lower_town_map_value_and_resume_input(TownMapBody *body) {
    body->context->rotation_x -= 0x200;
    if ((s16)body->context->rotation_x < 0) {
        body->context->rotation_x = 0;
        body->update = handle_town_map_input;
        body->timer = town_map_state_ids[body->type_id];
        body->next_update = town_map_state_values[body->type_id];
    }
}

/* Handles map confirm and cancel actions, zoom changes, player marker updates, and wrapped building
   selection. */
void handle_town_map_input(TownMapBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    GameWork *input = &g_game_work;
    u8 *selection_ids = body->entries;
    WindowModel *display_record;
    s16 state;

    if (town_map_status != 0) {
        body->update = restore_town_map_input_state;
        return;
    }

    state = body->type_id;
    if (state == 0) {
        s32 buttons;

        body->timer--;
        if ((s16)body->timer <= 0) {
            body->timer = 0;
            if (input->pressed_buttons & PAD_SECOND(PAD_UP)) {
                position->z.w.i += 0x10;
            }
            if (input->pressed_buttons & PAD_SECOND(PAD_DOWN)) {
                position->z.w.i -= 0x10;
            }
            buttons = input->pressed_buttons;
            if (buttons & PAD_CROSS) {
                town_map_status = 1;
                call_script(town_map_confirm_script);
                return;
            }
            if (buttons & PAD_CIRCLE) {
                town_map_status = 1;
                call_script(town_map_cancel_script);
                return;
            }
        } else {
            return;
        }
    } else if (state == 9) {
        advance_sprite_animation_and_textures(sprite);
        display_record = body->context;
        display_record->translation_x = view_reference_entity.x.w.i / 64 - 0x18;
        display_record = body->context;
        display_record->translation_y = view_reference_entity.y.w.i / 64 - 0x40;
        return;
    } else if (state == 10) {
        s32 selection_index_3;
        s32 selection_index_4;
        u8 selection_id;
        TownBuildingSlotRectangle *selection_positions;
        s32 buttons;

        advance_sprite_animation_and_textures(sprite);
        buttons = input->pressed_buttons;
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
        body->context->translation_x = selection_positions[selection_id].x - 0x18;

        selection_id = selection_ids[body->selection];
        display_record = body->context;
        display_record->translation_y = selection_positions[selection_id].y - 0x40;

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

    if (status == 0xFF) {
        handler = advance_town_map_countdown_callback;
    } else if (status == 0) {
        handler = handle_town_map_input;
    } else {
        return;
    }
    body->update = handler;
}

/* Clears the referenced runtime record and callback, then sets local and global removal flags. */
void release_town_map_record(TownMapBody *body) {
    int global_flags;
    clear_word(&body->context->unk_00);
    NODE_HEADER(body)->flags |= NODE_REMOVE;
    global_flags = object_flag_block.flags;
    NODE_HEADER(body)->update_callback = 0;
    object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
}
