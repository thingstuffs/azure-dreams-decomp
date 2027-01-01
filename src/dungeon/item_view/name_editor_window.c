/* The name editor for items and familiars: its action menu input, text editing, and part allocation and layout. */
#include "dungeon/item/category.h"
#include "engine/item.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "dungeon/item.h"
#include "dungeon/item_view/name_editor_window.h"
#include "dungeon/menu/state.h"
#include "shared/item_ids.h"
#include "shared/item_menu.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/text.h"
#include "engine/texture.h"
#include "engine/util/field_buffer.h"
#include "sdk/strcpy.h"
#include "shared/pad_state.h"
#include "slus.h"
#include "engine/util.h"

#define EDITOR_ACTION_COUNT 5

enum NameEditorWindowPart {
    ITEMWIN_PART_CURSOR = 1,
    EDITOR_PANEL_PART = 3,
    ITEMWIN_PART_LABELS = 5,
};

/* Runs the window action with that index. */
void dispatch_item_window_action(ItemWindowBody *window, s32 handler_index) {
    inventory_menu_handlers[handler_index](window);
}

/* Writes index times 16 minus 0x38 to the vertical offset of both linked entries. */
void set_item_window_cursor_row(struct ItemMenuPart **parts, s32 index) {
    s16 offset;

    offset = (index * 0x10) - 0x38;
    parts[ITEMWIN_PART_CURSOR]->position->y = offset;
    parts[2]->position->y = offset;
}

/* Returns zero without reading or changing state. */
s32 text_editor_returns_zero(ItemWindowBody *menu) { return 0; }

/* Puts the old name back when a name edit is cancelled: an item with a fallback text returns to it, others and
 * familiars get the saved copy. */
void restore_item_text_before_edit(ItemWindowBody *item_object) {
    s32 category;
    ItemWindowBody *object = item_object;
    ItemViewBody *owner_body;

    category = object->item_kind;
    owner_body = NODE_BODY(object->owner);
    if (category != ITEM_KIND_FAMILIAR) {
        if (owner_body->original_text != NULL) {
            ItemRecord *records;

            free_item_data_slot(category, owner_body->item_index);
            records = item_category_groups[object->item_kind].records.full;
            records[owner_body->item_index].unidentified_name = owner_body->original_text;
            return;
        }
    }
    strcpy(object->item_text, object->text_backup);
}

/*
 * Selects null data when the object byte-pair check passes, or inventory_default_entry_data
 * otherwise.
 */
void select_item_window_entry_data(ItemWindowBody *window_body) {
    if (has_text_editor_content(window_body->owner_body->children[ITEM_VIEW_SELECTION])) {
        window_body->parts[12]->handler = NULL;
        return;
    }

    window_body->parts[12]->handler = inventory_default_entry_data;
}

/* Returns whether the selected action is 4 and the item view's selection node fails the byte-pair content check. */
s32 is_final_action_text_empty(ItemWindowBody *window) {
    s32 check_passed;

    check_passed = 0;
    if (window->selected_action == 4) {
        check_passed = has_text_editor_content(window->owner_body->children[ITEM_VIEW_SELECTION]) == 0;
    }
    return check_passed;
}

/* Handles the name editor: Circle restores the old name, Cross runs the chosen action, Triangle selects the last
 * one, Up and Down move with repeat. */
void handle_item_window_input(ItemWindowBody *menu) {
    GameWork *input = &g_game_work;
    s32 selection_step;

    if (input->controller.held != 0 && menu->enabled != 0) {
        if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            install_mode_gated_callback(menu->owner);
            restore_item_text_before_edit(menu);
        } else if (input->controller.pressed & PAD_CROSS) {
            if (text_editor_returns_zero(menu) != 0 || is_final_action_text_empty(menu) != 0) {
                SD_Call(AUDIO_REFUSED);
            } else {
                if (menu->selected_action == 4) {
                    SD_Call(AUDIO_MENU_CONFIRM);
                } else {
                    SD_Call(AUDIO_ACCEPT);
                }
                dispatch_item_window_action(menu, menu->selected_action);
            }
        } else if (input->controller.pressed & PAD_TRIANGLE) {
            menu->selected_action = 4;
            set_item_window_cursor_row(menu->parts, menu->selected_action);
        } else if (input->controller.held & (PAD_UP | PAD_DOWN)) {
            selection_step = 0;
            if (input->controller.pressed & (PAD_UP | PAD_DOWN)) {
                menu->repeat_ticks = 0;
                if (input->controller.pressed & PAD_UP) {
                    selection_step = -1;
                } else if (input->controller.pressed & PAD_DOWN) {
                    selection_step = 1;
                }
            } else {
                if (menu->repeat_ticks >= 9) {
                    menu->repeat_ticks--;
                    if (input->controller.held & PAD_UP) {
                        selection_step = -1;
                    } else if (input->controller.held & PAD_DOWN) {
                        selection_step = 1;
                    }
                } else {
                    menu->repeat_ticks++;
                }
            }
            if (selection_step != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                menu->selected_action =
                    advance_index_with_single_wrap(selection_step, menu->selected_action, EDITOR_ACTION_COUNT);
                set_item_window_cursor_row(menu->parts, menu->selected_action);
            }
        }
    }

    select_item_window_entry_data(menu);
}

void update_text_editor_actions(ItemWindowBody *menu) { handle_item_window_input(menu); }

/* Open the text editor by scaling it vertically over five updates. Handle input throughout and switch to
 * update_text_editor_actions on the fifth. */
void step_text_editor_open_animation(ItemWindowBody *window) {
    s32 t;

    t = window->opening_step;
    window->draw_root.display->scale_y = t << 10;
    window->opening_step++;
    if (window->opening_step >= 5) {
        window->opening_step = 0;
        NODE_HEADER(window)->update_callback = update_text_editor_actions;
    }
    handle_item_window_input(window);
}

/* Clears the word addressed by the entry field at offset 4. */
void clear_item_window_entry_data(struct ItemMenuPart **parts) {
    parts[ITEMWIN_PART_CURSOR]->handler = NULL;
}

/* Stores menu_cursor_marker_widget_resource through the destination field at offset 4. */
void set_item_window_entry_default_data(struct ItemMenuPart **parts) {
    parts[ITEMWIN_PART_CURSOR]->handler = menu_cursor_marker_widget_resource;
}

/* Initializes five 12-byte sprite entries at 16-pixel intervals and marks the last entry as the
   terminator. */
ColorCommand *init_action_row_sprites(ColorCommand *entries) {
    s32 entryIndex;
    s32 color;

    for (entryIndex = 0; entryIndex < EDITOR_ACTION_COUNT; entryIndex++) {
        entries[entryIndex].code = GPU_POLY_F4;
        color = item_window_row_color;
        entries[entryIndex].y = (entryIndex * 16) - 62;
        entries[entryIndex].x = 2;
        entries[entryIndex].width = 12;
        entries[entryIndex].height = 12;
        entries[entryIndex].color = color;
    }
    entries[entryIndex - 1].flags = DISPLAY_LAST;
    return entries;
}

/* Sets up the editor's first command, a black 48 by 88 flat quad at (-24, 4), and sets its end bit. */
void init_large_editor_descriptor(ColorCommand *packet) {
    s32 zero;
    s32 color;

    zero = GPU_RGB_BLACK;
    packet->code = GPU_POLY_F4;
    color = *&zero;
    packet->x = -24;
    packet->y = 4;
    packet->width = 48;
    packet->height = 88;
    packet->color = color;
    packet->flags |= DISPLAY_LAST;
}

/* Set up a 12 by 12 quad at (2, 2). It ends the cursor list for part 2. */
void init_small_editor_descriptor(ColorCommand *packet) {
    s32 initial_color;
    s32 color;
    u8 flags;

    initial_color = 0xB8C8;
    packet->code = GPU_POLY_F4;
    color = *&initial_color;
    flags = packet->flags;
    packet->x = 2;
    packet->y = 2;
    packet->width = 12;
    packet->height = 12;
    packet->color = color;
    packet->flags = flags | DISPLAY_LAST;
}

/* Links the item window's parts in the reverse order of item_window_chain_indices and returns the head of the chain. */
struct ItemMenuPart *create_item_window_chain(struct ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, item_window_chain_indices, 13);
}

/* Sets up the item window's draw block and position from the defaults, with its place, depth, zero vertical scale
 * and drawing order. */
void init_item_window_display_defaults(ItemWindowBody *unused, ItemMenuDisplayLinks *links, MenuDisplayBlock *patch,
                                       ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *patch_defaults = &display_block_defaults;
    DisplayPositionWords *state_defaults = &display_vector_defaults;
    s32 *state_first_word;

    patch->words[0] = patch_defaults->words[0];
    state_first_word = &state_defaults->rotation_xy;
    patch->words[1] = patch_defaults->words[1];
    patch->words[2] = patch_defaults->words[2];
    patch->words[3] = patch_defaults->words[3];

    position->words.rotation_xy = *state_first_word;
    position->words.rotation_z_offset_x = state_defaults->rotation_z_offset_x;
    position->words.offset_yz = state_defaults->offset_yz;

    links->display = &patch->fields;
    links->position = position;
    links->draw_commands = NULL;

    links->display->x = 44;
    links->display->y = -8;
    links->display->depth = 512;
    links->display->scale_y = 0;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

/* Gives the name editor's parts their graphics and positions, among them the cursor marks, the command labels and
 * five rows. */
void init_item_window_layout(ItemWindowBody *window, struct ItemMenuPart **parts) {
    s32 part_index;

    parts[0]->handler = item_window_part_0_widget_resource;
    parts[0]->position->y = 0;

    parts[ITEMWIN_PART_CURSOR]->handler = menu_cursor_marker_widget_resource;
    parts[ITEMWIN_PART_CURSOR]->position->x = -20;

    parts[2]->handler = &window->commands[1];
    parts[2]->position->x = -20;
    set_item_window_cursor_row(parts, 0);

    parts[EDITOR_PANEL_PART]->handler = window->commands;
    parts[EDITOR_PANEL_PART]->position->y = -64;
    init_action_row_sprites(&window->commands[2]);

    parts[4]->handler = &window->commands[2];
    parts[4]->position->x = -20;
    parts[4]->position->y = 8;

    parts[ITEMWIN_PART_LABELS]->handler =
        create_label_glyph_entries(item_window_editor_command_labels, GLYPH_BASE_STYLE);
    parts[ITEMWIN_PART_LABELS]->position->x = 124;
    parts[ITEMWIN_PART_LABELS]->position->y = 72;

    for (part_index = 6; part_index < 11; part_index++) {
        parts[part_index]->handler = item_window_row_widget_resource;
        parts[part_index]->position->x = -12;
        parts[part_index]->position->y = (part_index - 6) * 16 - 41;
    }

    select_item_window_entry_data(window);
    parts[12]->position->x = -12;
    parts[12]->position->y = 23;
}

/* Sets up the text editor's two commands, stores the item kind and owner, backs up the text and starts the opening
 * animation. */
void init_text_editor_context(ItemWindowBody *window, ObjectNodeHeader *owner, s32 item_kind, char *text) {
    init_large_editor_descriptor(&window->commands[0]);
    init_small_editor_descriptor(&window->commands[1]);
    window->item_kind = item_kind;
    window->owner = owner;
    window->owner_body = NODE_BODY(owner);
    window->item_text = text;
    strcpy(window->text_backup, window->item_text);
    NODE_HEADER(window)->update_callback = step_text_editor_open_animation;
}

/*
 * Starts the text editor, sets up the window's draw block and position and lays out its parts.
 */
void init_item_window_object(ItemWindowBody *window, ObjectNodeHeader *owner, s32 item_kind, char *text) {
    init_text_editor_context(window, owner, item_kind, text);
    init_item_window_display_defaults(window, &window->draw_root, &window->display, &window->position);
    init_item_window_layout(window, window->parts);
}

/* Allocates the name editor's parts and commands and gives 13 parts one default vector. Returns 1, or 0 if an
 * allocation fails. */
s32 alloc_item_window_buffers(ItemWindowBody *window, s32 entry_count) {
    s32 success = 0;
    void **buffer = window->buffers;
    struct ItemMenuPart **parts;
    ColorCommand *commands;

    parts = rebuild_pointer_pool(buffer, entry_count, 6);
    window->parts = parts;
    if (parts != NULL) {
        commands = append_allocated_node_body(buffer, 6);
        window->commands = commands;
        if (commands != NULL) {
            window->part_vector.words.rotation_xy = display_vector_defaults.rotation_xy;
            window->part_vector.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
            window->part_vector.words.offset_yz = display_vector_defaults.offset_yz;
            set_menu_part_vectors(window->parts, &window->part_vector, 13);
            success = 1;
        }
    }
    return success;
}

/* Creates the name editor window for a text, enables it and returns it, or 0 if it cannot be set up. */
ObjectNodeHeader *create_item_window(ObjectNodeHeader *parent, s32 item_kind, char *text) {
    ObjectNodeHeader *obj;
    ItemWindowBody *window;

    obj = alloc_flagged_object_node(0);
    window = NODE_BODY(obj);
    if (obj != NULL) {
        if (alloc_item_window_buffers(window, 13) != 0) {
            obj->sprite = (SpriteFrameState *)&window->draw_root;
            window->draw_root.next = create_item_window_chain(window->parts);
            init_item_window_object(window, parent, item_kind, text);
            register_node(obj, draw_tinted_node_sprites_scratch);
            enable_item_window(obj);
        } else {
            release_null_terminated_entries(window->buffers);
            obj->flags |= NODE_REMOVE;
            obj = NULL;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return obj;
}

/* Flags the referenced object for removal and clears its handle. */
void release_item_window_handle(struct ItemMenuPart **parts) {
    flag_optional_object_for_removal(parts[ITEMWIN_PART_LABELS]->handler);
    parts[ITEMWIN_PART_LABELS]->handler = NULL;
}

/*
 * For a nonnull object, releases its referenced handle and display entries, then sets the object
 * and global removal flags.
 */
void close_item_window(ObjectNodeHeader *object) {
    u16 object_flags;
    s32 global_flags;

    if (object != NULL) {
        ItemWindowBody *body = NODE_BODY(object);

        release_item_window_handle(body->parts);
        release_null_terminated_entries(body->buffers);
        object_flags = object->flags;
        global_flags = object_flag_block.flags;
        object->flags = object_flags | NODE_REMOVE;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
    }
}

/* Disables the item window and hides its cursor marker. */
void disable_item_window(ObjectNodeHeader *node) {
    ItemWindowBody *window;

    window = NODE_BODY(node);
    window->enabled = 0;
    clear_item_window_entry_data(window->parts);
}

/* Enables the item window and gives its second part the cursor marker again. */
void enable_item_window(ObjectNodeHeader *node) {
    ItemWindowBody *window;

    window = NODE_BODY(node);
    window->enabled = 1;
    set_item_window_entry_default_data(window->parts);
}

/* Selects action 4 of the item window and moves the cursor to that row. */
void select_item_window_final_action(ObjectNodeHeader *node) {
    ItemWindowBody *window;

    window = NODE_BODY(node);
    window->selected_action = 4;
    set_item_window_cursor_row(window->parts, 4);
}
