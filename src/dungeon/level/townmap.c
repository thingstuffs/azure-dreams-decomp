#include "engine/graphics/sprite_animation.h"
/* Map resource loading, linked display objects, marker updates, and building selection input. */

struct ObjectNodeHeader;
#include "dungeon/level/townmap.h"
#include "engine/cd.h"
#include "engine/script.h"
#include "dungeon/level.h"


/* Loads the requested map resource, then schedules resource 1 or clears the request after resource 1
   loads. */
void process_pending_resource_load(void)
{
    s32 entry_result;
    s32 *catalog_entries;

    if (town_resource_request != 0) {
        DrawSync(0);
        catalog_entries = &town_resource_descriptors[15];
        /* The shared slot stores a four-byte PSX address. */
        entry_result = (s32)(unsigned long)load_cd_resource(catalog_entries[town_resource_request]);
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
s32 town_map_set(s32 value_7c, s32 value_78) {
    register s32 count;
    void *objects[11];
    void *resources[11];
    void **object_cursor;
    void **resource_cursor;
    void *object;
    void *resource;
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
                clear_word(*resource_cursor);
            } while (resource_cursor != resources);
        }
        return 0;
    }

    object_cursor = objects;
    resource_cursor = resources;
    count = 0;
    {
        s8 *link_slots = town_map_link_slots;
        while (1) {
            s8 linked_slot = *(s8 *)(count + (unsigned long)link_slots);
            void *linked_data;
            if (linked_slot == count) {
                linked_data = 0;
            } else {
                linked_data = NODE_BODY(objects[linked_slot]);
            }
            {
                struct object_data {
                    u8 pad[0x74];
                    s32 field_74;
                    s32 field_78;
                    s32 field_7c;
                } *payload = (struct object_data *)NODE_BODY(*object_cursor);
                payload->field_74 = 0;
                payload->field_78 = value_78;
                payload->field_7c = value_7c;
                initialize_town_map_object_state(count++, linked_data, *object_cursor++, *resource_cursor++);
            }
            if (count >= 11) {
                town_map_status = 0;
                return 1;
            }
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
void initialize_town_map_object_state(s32 mode, s32 *list, ObjectNodeHeader *init_context, Rec_D_80081FDC *target_object) {
    ObjectNodeHeader *context = init_context;
    Rec_D_80081FDC *object = target_object;
    TownMapBody *record;
    ObjectPosition *transform;
    SpriteFrameState *display;
    s32 list_value;
    u32 *mode_table;
    u32 mode_entry;


    context->update_callback = run_map_object_callback;
    register_node(context, &town_map_tag);
    transform = context->position;
    display = context->sprite;

    record = NODE_BODY(context);
    list_value = 0;
    if (list != 0) {
        list_value = *list;
    }
    init_unit_scale_record(object, list_value);
    mode_table = D_800CFB74;
    record->context = object;
    object->unk_60 = 2;
    record->unk_04 = 0;
    record->type_id = (u16)mode;
    mode_entry = mode_table[mode];
    if (mode_entry != 0) {
        record->window_callback = &D_80037714;
        copy_window_params(record, mode_entry);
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
    *(s16 *)&record->timer = (s16)(s8)town_map_countdown_ticks[mode];
    record->next_update = D_800CFC44[mode];
    if (mode == 9) {
        unlink_node_if_registered(record);
    }
}

/* Calls the current map update with its node position and sprite. */
void run_map_object_callback(TownMapBody *object, ObjectPosition *position, SpriteFrameState *sprite) {
    TownMapUpdate update = object->update;
    update(object, position, sprite);
}

void advance_town_map_countdown_callback(town_map_7FFEE2A0_Struct_7FFEE2A0 *state, ObjectPosition *position, SpriteFrameState *sprite) {
    state->unk64--;
    if (state->unk64 < 0) {
        void (*next_callback)(void *, void *, void *) = state->unk6C;
        state->unk68 = next_callback;
        next_callback(state, position, sprite);
    }
}

/* Reduces the map object's field at 0x0A by 256 until zero, then installs its input handler. */
void lower_town_map_object_value_to_input(town_map_7FFEE2E4_S_8008BA44_0 *state) {
    town_map_7FFEE2E4_S_8008BA44_1 *object;
    town_map_7FFEE2E4_S_8008BA44_2 *checked_object;
    s32 next_value;

    object = state->unk_00;
    object->unk_0A = (u16) (object->unk_0A - 0x100);
    checked_object = state->unk_00;
    if ((s16) checked_object->unk_0A < 0) {
        checked_object->unk_0A = 0U;
        state->unk_68 = (s32 *)handle_town_map_input;
        state->town_map_7FFEE2E4_unk_64 = (s16) (s8) town_map_state_ids[state->unk_66];
        next_value = town_map_state_values[state->unk_66];
        state->town_map_7FFEE2E4_unk_64 = 0x16;
        state->unk_6C = next_value;
    }
}

/*
 * Subtracts 0x200 from the inner field at offset 0x0A; once negative, clamps it to zero and
 * restores indexed town-map input state.
 */
void lower_town_map_value_to_input(town_map_7FFEE36C_MainStruct *state) {
    state->sub->unkA -= 0x200;
    if ((s16)state->sub->unkA < 0) {
        state->sub->unkA = 0;
        state->update = (void *)handle_town_map_input;
        state->timer = (s8)town_map_state_ids[state->type_id];
        state->next_update = town_map_state_values[state->type_id];
    }
}

/*
 * Adds 0x200 to the inner field at offset 8; once positive, clamps it to zero and restores indexed
 * town-map input state.
 */
void raise_town_map_value_to_input(town_map_7FFEE3F0_Actor *actor) {
    town_map_7FFEE3F0_SubStruct *sub = actor->sub;

    sub->rotation_x += 0x200;
    if ((s16)actor->sub->rotation_x > 0) {
        actor->sub->rotation_x = 0;
        actor->update = (void *)handle_town_map_input;
        actor->timer = town_map_state_ids[actor->type_id];
        actor->next_update = town_map_state_values[actor->type_id];
    }
}

/*
 * Subtracts 0x200 from the inner field at offset 8; once negative, clamps it to zero and restores
 * indexed town-map input state.
 */
void lower_town_map_value_and_resume_input(town_map_7FFEE474_MainStruct *object) {
    object->sub->unk8 -= 0x200;
    if ((s16)object->sub->unk8 < 0) {
        object->sub->unk8 = 0;
        object->update = (void *)handle_town_map_input;
        object->timer = (s8)town_map_state_ids[object->type_id];
        object->next_update = town_map_state_values[object->type_id];
    }
}

/* Handles map confirm and cancel actions, zoom changes, player marker updates, and wrapped building
   selection. */
void handle_town_map_input(town_map_7FFEE4F8_S_8008BC58_0 *object, ObjectPosition *view_params, void *update_context)
{
    GameWork *input = &g_game_work;
    u8 *selection_ids = object->unk_7C;
    town_map_7FFEE4F8_S_8008BC58_3 *display_record;
    s16 state;

    if (town_map_status != 0) {
        object->unk_68 = (void *)restore_town_map_input_state;
        return;
    }

    state = object->unk_66;
    if (state == 0) {
        u16 input_delay;
        s32 buttons;

        input_delay = object->unk_64 - 1;
        object->unk_64 = input_delay;
        if ((input_delay << 16) <= 0) {
            object->unk_64 = 0;
            if ((input->pressed_buttons) & 0x10000000) {
                view_params->z.w.i += 0x10;
            }
            if ((input->pressed_buttons) & 0x40000000) {
                view_params->z.w.i -= 0x10;
            }
            buttons = (input->pressed_buttons);
            if (buttons & 0x40) {
                town_map_status = 1;
                call_script(town_map_confirm_script);
                return;
            }
            if (buttons & 0x20) {
                town_map_status = 1;
                call_script(town_map_cancel_script);
                return;
            }
        } else {
            return;
        }
    } else if (state == 9) {
        s32 x;
        s32 y;

        advance_sprite_animation_and_textures(update_context);
        display_record = *(town_map_7FFEE4F8_S_8008BC58_3 **)object;
        x = view_reference_entity.x.w.i / 64 - 0x18;
        display_record->unk_30 = x;
        display_record = *(town_map_7FFEE4F8_S_8008BC58_3 **)object;
        y = view_reference_entity.y.w.i / 64 - 0x40;
        display_record->unk_34 = y;
        return;
    } else if (state == 10) {
        s32 selection_index;
        s32 selection_index_2;
        s32 selection_index_3;
        s32 selection_index_4;
        s32 selection_index_5;
        s32 selection_index_6;
        u8 selection_id;
        TownBuildingSlotRectangle *selection_positions;
        s32 buttons;

        advance_sprite_animation_and_textures(update_context);
        buttons = (input->pressed_buttons);
        if (buttons & 0x6000) {
            selection_index = object->unk_74 + 1;
            object->unk_74 = selection_index;
            if (selection_index >= object->unk_78) {
                object->unk_74 = 0;
            }
            write_town_map_resource_command(selection_ids[object->unk_74]);
        } else if (buttons & 0x9000) {
            selection_index_2 = object->unk_74 - 1;
            object->unk_74 = selection_index_2;
            if (selection_index_2 < 0) {
                selection_index_3 = object->unk_78 - 1;
                object->unk_74 = selection_index_3;
            }
            write_town_map_resource_command(selection_ids[object->unk_74]);
        }

        selection_index_4 = object->unk_74;
        selection_positions = town_building_slot_rectangles;
        selection_id = selection_ids[selection_index_4];
        (*(town_map_7FFEE4F8_S_8008BC58_3 **)object)->unk_30 = selection_positions[selection_id].x - 0x18;

        selection_index_5 = object->unk_74;
        selection_id = selection_ids[selection_index_5];
        display_record = *(town_map_7FFEE4F8_S_8008BC58_3 **)object;
        display_record->unk_34 = selection_positions[selection_id].y - 0x40;

        selection_index_6 = object->unk_74;
        selection_id = selection_ids[selection_index_6];
        town_map_selection = selection_id;
    }

    return;
}

/*
 * Selects the countdown callback for map status 0xFF or the input handler for status zero; leaves
 * other statuses unchanged.
 */
void restore_town_map_input_state(town_map_7FFEE778_S_8008BED8_0 *state) {
    s32 *handler;
    u32 status = town_map_status;

    if (status == 0xFF) {
        handler = (s32 *)advance_town_map_countdown_callback;
    } else if (status == 0) {
        handler = (s32 *)handle_town_map_input;
    } else {
        return;
    }
    state->unk_68 = handler;
}

/* Clears the referenced runtime record and callback, then sets local and global removal flags. */
void release_town_map_record(TownMapBody *body) {
    int global_flags;
    clear_word(&body->context->unk_00);
    NODE_HEADER(body)->flags |= 0x8000;
    global_flags = object_flag_block.flags;
    NODE_HEADER(body)->update_callback = 0;
    object_flag_block.flags = global_flags | 0x8000;
}
