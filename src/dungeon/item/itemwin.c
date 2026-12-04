/* Inventory action menu input, item text editing, and widget allocation and layout. */
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "dungeon/item.h"
#include "dungeon/item/itemwin.h"
#include "dungeon/menu/state.h"
#include "records/Rec_func_80025D28_arg0.h"
#include "shared/item_ids.h"
#include "shared/item_menu.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "engine/util/field_buffer.h"
#include "sdk/strcpy.h"


/*
 * Calls the indexed inventory_menu_handlers entry with the context and the address of that handler
 * entry.
 */
void dispatch_item_window_action(void *context, s32 handler_index) {
    DispatchFunc *table;
    DispatchFunc *handler_entry;

    table = inventory_menu_handlers;
    handler_entry = table + handler_index;
    (*handler_entry)(context, handler_entry);
}

/* Writes index times 16 minus 0x38 to the vertical offset of both linked entries. */
void set_item_window_cursor_row(struct ItemMenuPart **parts, s32 index) {
    s16 offset;

    offset = (index * 0x10) - 0x38;
    parts[1]->position->y = offset;
    parts[2]->position->y = offset;
}

/* Returns zero without reading or changing state. */
s32 inventory_menu_returns_zero(void *menu) { return 0; }

/* Restores the saved item category record when present, otherwise copies the original text back. */
void restore_item_text_before_edit(void *item_object)
{
    s32 category;
    ItemWindowBody *object = (ItemWindowBody *)item_object;
    ItemViewBody *subobject;

    category = object->item_kind;
    subobject = NODE_BODY(object->owner);
    if (category != ITEM_KIND_FAMILIAR) {
        if (subobject->fallback_text != 0) {
            free_item_data_slot(category, subobject->item_index);
            item_category_groups[object->item_kind]
            .records[subobject->item_index].value =
                (s32)(unsigned long)subobject->fallback_text;
            return;
        }
    }
    strcpy(object->item_text, object->text_backup);
}

/*
 * Selects null data when the object byte-pair check passes, or inventory_default_entry_data
 * otherwise.
 */
void select_item_window_entry_data(void *object)
{
    if (has_text_editor_content(*(s32 *)((u8 *)*(void **)((u8 *)object + 0x18) + 0x28))) {
        **(void ***)((u8 *)*(void **)((u8 *)object + 0x54) + 0x30) = 0;
        return;
    }

    **(void ***)((u8 *)*(void **)((u8 *)object + 0x54) + 0x30) = inventory_default_entry_data;
}

/* Returns whether the context is type 4 and its linked object fails the byte-pair content check. */
s32 is_final_action_text_empty(Rec_func_80025850_arg0 *context) {
    s32 check_passed;

    check_passed = 0;
    if (context->unk_08 == 4) {
        check_passed = has_text_editor_content(((ovl_1830850_818109CC_S_800259CC_2 *)context->unk_18)->unk_28) == 0;
    }
    return check_passed;
}

/* Handles inventory cancel and activation buttons and moves among five actions with held-button repeat. */
void handle_item_window_input(ItemWindowBody *menu) {
    GameWork *input = &g_game_work;
    s32 selection_step;

    if (input->buttons != 0 && menu->enabled != 0) {
        if (input->pressed_buttons & 0x20) {
            SD_Call(AUDIO_CANCEL);
            install_mode_gated_callback(menu->owner);
            restore_item_text_before_edit(menu);
        } else if (input->pressed_buttons & 0x40) {
            if (inventory_menu_returns_zero(menu) != 0 || is_final_action_text_empty(menu) != 0) {
                SD_Call(0x506);
            } else {
                if (menu->selected_action == 4) {
                    SD_Call(AUDIO_MENU_CONFIRM);
                } else {
                    SD_Call(AUDIO_ACCEPT);
                }
                dispatch_item_window_action(menu, menu->selected_action);
            }
        } else if (input->pressed_buttons & 0x10) {
            menu->selected_action = 4;
            set_item_window_cursor_row(menu->parts, menu->selected_action);
        } else if (input->buttons & 0x5000) {
            selection_step = 0;
            if (input->pressed_buttons & 0x5000) {
                menu->repeat_ticks = 0;
                if (input->pressed_buttons & 0x1000) {
                    selection_step = -1;
                } else if (input->pressed_buttons & 0x4000) {
                    selection_step = 1;
                }
            } else {
                if (menu->repeat_ticks >= 9) {
                    menu->repeat_ticks = menu->repeat_ticks - 1;
                    if (input->buttons & 0x1000) {
                        selection_step = -1;
                    } else if (input->buttons & 0x4000) {
                        selection_step = 1;
                    }
                } else {
                    menu->repeat_ticks = menu->repeat_ticks + 1;
                }
            }
            if (selection_step != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                menu->selected_action = advance_index_with_single_wrap(selection_step, menu->selected_action, 5);
                set_item_window_cursor_row(menu->parts, menu->selected_action);
            }
        }
    }

    select_item_window_entry_data(menu);
}

/* Calls handle_item_window_input with menu. */
void update_inventory_menu(void *menu) { handle_item_window_input(menu); }

/* Steps the inventory opening transform for five updates, then installs its regular menu callback. */
void step_inventory_open_animation(ItemWindowBody *entity) {
    s32 next_state;
    s32 t;

    t = entity->opening_step;
    entity->draw_root.block->fields.scale_y = t << 10;
    next_state = entity->opening_step + 1;
    entity->opening_step = next_state;
    if (next_state >= 5) {
        entity->opening_step = 0;
        NODE_HEADER(entity)->update_callback = (void *)update_inventory_menu;
    }
    handle_item_window_input(entity);
}

/* Clears the word addressed by the entry field at offset 4. */
void clear_item_window_entry_data(struct ItemMenuPart **parts) {
    parts[1]->handler = 0;
}

/* Stores D_800789B8 through the destination field at offset 4. */
void set_item_window_entry_default_data(struct ItemMenuPart **parts) {
    parts[1]->handler = D_800789B8;
}

/* Initializes five 12-byte sprite entries at 16-pixel intervals and marks the last entry as the
   terminator. */
void *init_action_row_sprites(void *entryBuffer) {
    s32 entryIndex;
    s32 sharedEntryValue;
    ovl_1830850_81810C6C_Entry *entries;

    entryIndex = 0;
    entries = entryBuffer;
    do {
        entries[entryIndex].f1 = 40;
        sharedEntryValue = inventory_shared_entry_value;
        entries[entryIndex].f3 = (entryIndex * 16) - 62;
        entries[entryIndex].f2 = 2;
        entries[entryIndex].f10 = 12;
        entries[entryIndex].f11 = 12;
        entries[entryIndex].f4 = sharedEntryValue;
        entryIndex += 1;
    } while (entryIndex < 5);
    ((ovl_1830850_81810C6C_Entry *)((entryIndex * 12) + entryBuffer))[-1].f0 = 128;
    return entryBuffer;
}

/* Initializes the large inventory sprite descriptor with a zero payload and sets its end bit. */
void init_large_editor_descriptor(ovl_1830850_81810CD8_S_80025CD8_0 *packet) {
    s32 zero;
    s32 payload;

    zero = 0;
    packet->unk_01 = 0x28;
    payload = *&zero;
    packet->unk_02 = -0x18;
    packet->unk_03 = 4;
    packet->unk_0A = 0x30;
    packet->unk_0B = 0x58;
    packet->unk_04 = payload;
    packet->unk_00 |= 0x80;
}

/* Initializes the small inventory sprite descriptor with payload 0xB8C8 and sets its end bit. */
void init_small_editor_descriptor(Rec_func_80025D28_arg0 *packet) {
    s32 initial_payload;
    s32 payload;
    u8 flags;

    initial_payload = 0xB8C8;
    packet->unk_01 = 0x28;
    payload = *&initial_payload;
    flags = packet->unk_00;
    packet->unk_02 = 2;
    packet->unk_03 = 2;
    packet->unk_0A = 0xC;
    packet->unk_0B = 0xC;
    packet->unk_04 = payload;
    packet->unk_00 = (u8)(flags | 0x80);
}

/*
 * Calls build_reverse_indexed_chain with context, item_window_chain_indices, 13 and returns its
 * result.
 */
struct ItemMenuPart *create_item_window_chain(struct ItemMenuPart **parts) {
    return (ItemMenuPart *)build_reverse_indexed_chain((S_800491F4 **)parts,
                                                       item_window_chain_indices, 13);
}

/* Copies default display records into the inventory widget and sets its position, depth, and flags. */
void init_item_window_display_defaults(void *unused, ItemWindowDrawRoot *owner, MenuDisplayBlock *patch,
                                       DisplayPositionWords *state) {
    MenuDisplayBlock *patch_defaults = &display_block_defaults;
    DisplayPositionWords *state_defaults = &display_vector_defaults;
    s32 *state_first_word;

    patch->words[0] = patch_defaults->words[0];
    state_first_word = &state_defaults->unk0;
    patch->words[1] = patch_defaults->words[1];
    patch->words[2] = patch_defaults->words[2];
    patch->words[3] = patch_defaults->words[3];

    state->unk0 = *state_first_word;
    state->unk4 = state_defaults->unk4;
    state->unk8 = state_defaults->unk8;

    owner->block = patch;
    owner->vector = state;
    owner->draw_commands = 0;

    owner->block->fields.x = 0x2C;
    owner->block->fields.y = -8;
    owner->block->fields.depth = 0x200;
    owner->block->fields.scale_y = 0;
    owner->block->fields.mode = 4;
}

/* Assigns inventory widget resources, text buffers, action rows, and their display offsets. */
void initialize_item_window_layout(ItemWindowBody *source, struct ItemMenuPart **owners)
{
    s32 owner_idx;

    owners[0]->handler = D_80078C10;
    owners[0]->position->y = 0;

    owners[1]->handler = D_800789B8;
    owners[1]->position->x = -20;

    owners[2]->handler = source->commands + 12;
    owners[2]->position->x = -20;
    set_item_window_cursor_row(owners, 0);

    owners[3]->handler = source->commands;
    owners[3]->position->y = -64;
    init_action_row_sprites(source->commands + 24);

    owners[4]->handler = source->commands + 24;
    owners[4]->position->x = -20;
    owners[4]->position->y = 8;

    owners[5]->handler = func_8004DC14(item_window_editor_command_labels, 0);
    owners[5]->position->x = 124;
    owners[5]->position->y = 72;

    for (owner_idx = 6; owner_idx < 11; owner_idx++) {
        owners[owner_idx]->handler = item_window_row_widget_resource;
        owners[owner_idx]->position->x = -12;
        owners[owner_idx]->position->y = (owner_idx * 16) - 137;
    }

    select_item_window_entry_data(source);
    owners[12]->position->x = -12;
    owners[12]->position->y = 23;
}

/* Initializes editor sprite descriptors, stores the edit range, backs up the text, and starts its
   opening update. */
void initialize_text_editor_context(void *object, s32 range_start, s32 initial_value, s32 text_addr)
{
    u8 *data = object;
    ItemWindowBody *window = (ItemWindowBody *)object;

    init_large_editor_descriptor(*(s32 *)(data + 0x74));
    init_small_editor_descriptor(*(s32 *)(data + 0x74) + 0xC);
    window->item_kind = initial_value;
    *(s32 *)(data + 0x14) = range_start;
    *(s32 *)(data + 0x18) = range_start + 0x20;
    window->item_text = (char *)(unsigned long)text_addr;
    strcpy(window->text_backup, window->item_text);
    NODE_HEADER(window)->update_callback = step_inventory_open_animation;
}

/*
 * Initializes the text editor context, binds the three embedded owner-data blocks, and initializes
 * pointers from the linked owner state.
 */
void init_item_window_object(void *object, s32 init_value, s32 init_value_2, s32 init_value_3) {
    ItemWindowBody *state = (ItemWindowBody *)object;

    initialize_text_editor_context(object, init_value, init_value_2, init_value_3);
    init_item_window_display_defaults(object, &state->draw_root, &state->display, &state->position);
    initialize_item_window_layout(state, state->parts);
}

/* Allocates inventory widget buffers, copies the default vector, and shares it among 13 entries. */
s32 allocate_item_window_buffers(ItemWindowBody *state, s32 input)
{
    s32 success = 0;
    s32 *buffer = state->buffers;
    void *call_result;

    call_result = rebuild_pointer_pool(buffer, input, 6);
    state->parts = call_result;
    if (call_result != 0) {
        call_result = append_allocated_node_body(buffer, 6);
        state->commands = call_result;
        if (call_result != 0) {
            state->part_vector.unk0 = display_vector_defaults.unk0;
            state->part_vector.unk4 = display_vector_defaults.unk4;
            state->part_vector.unk8 = display_vector_defaults.unk8;
            set_menu_part_vectors(state->parts, &state->part_vector, 13);
            success = 1;
        }
    }
    return success;
}

/* Creates an inventory editor child with buffers and drawing, retiring the object if buffer setup fails. */
ovl_1830850_81811168_DungeonObj81811168 *create_item_window(s32 parent_obj, s32 initial_value, s32 text_addr)
{
    ovl_1830850_81811168_DungeonObj81811168 *obj;
    ItemWindowBody *state;

    obj = allocate_flagged_object_node(0);
    state = &obj->body;
    if (obj != 0) {
        if (allocate_item_window_buffers(state, 13) != 0) {
            obj->draw_root = &state->draw_root;
            state->draw_root.next = create_item_window_chain(state->parts);
            init_item_window_object(state, parent_obj, initial_value, text_addr);
            register_node(obj, (void *)draw_tinted_node_sprites_scratch);
            enable_item_window(obj);
        } else {
            release_null_terminated_entries(state->buffers);
            obj->flags1E |= 0x8000;
            obj = 0;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return obj;
}

/* Flags the referenced object for removal and clears its handle. */
void release_item_window_handle(ovl_1830850_81811250_S_80026250_0 *context) {
    flag_optional_object_for_removal(*context->unk_14);
    *context->unk_14 = 0;
}

/*
 * For a nonnull object, releases its referenced handle and display entries, then sets the object
 * and global removal flags.
 */
void close_item_window(void *object)
{
    u16 object_flags;
    s32 global_flags;

    if (object != 0) {
        release_item_window_handle(*(void **)((u8 *)object + 0x74));
        release_null_terminated_entries(((u8 *)object + 0x78));
        object_flags = *(u16 *)((u8 *)object + 0x1E);
        global_flags = object_flag_block.flags;
        *(u16 *)((u8 *)object + 0x1E) = object_flags | 0x8000;
        object_flag_block.flags = global_flags | 0x8000;
    }
}

/* Clears the data word at offset 0x10 and the referenced entry value in the object payload. */
void disable_item_window(s32 object_addr) {
    ItemWindowBody *object_data;

    object_data = object_addr + 0x20;
    object_data->enabled = 0;
    clear_item_window_entry_data(object_data->parts);
}

/* Sets the payload state to 1 and restores its destination byte pointer. */
void enable_item_window(s32 object_addr) {
    ItemWindowBody *state;

    state = object_addr + 0x20;
    state->enabled = 1;
    set_item_window_entry_default_data(state->parts);
}

/* Sets the payload type to 4 and positions both linked entries for index 4. */
void select_item_window_final_action(s32 object_addr) {
    ItemWindowBody *state;

    state = object_addr + 0x20;
    state->selected_action = 4;
    set_item_window_cursor_row(state->parts, 4);
}
