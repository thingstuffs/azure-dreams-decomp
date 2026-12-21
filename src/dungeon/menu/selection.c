/* Selection menu input, widget descriptors, child allocation, and text-content checks. */
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "shared/item_menu.h"
#include "dungeon/menu.h"
#include "dungeon/menu/selection.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/texture.h"


/* Sets the x offset of part 1's position to index times eight minus 0x18. */
void position_text_editor_cursor(ItemMenuPart **parts, s32 index) {
    parts[1]->position->x = (s16) ((index * 8) - 0x18);
}

/*
 * Calls advance_index_with_single_wrap with target, input_value,
 * text_editor_pair_limits[lookup_index] and returns its result.
 */
s32 wrap_text_editor_selection(s32 input_value, s32 target, s32 lookup_index)
{
    return advance_index_with_single_wrap(target, input_value, text_editor_pair_limits[lookup_index]);
}

/*
 * Releases the previous object handle, creates a replacement through func_8004DC14 with mode zero,
 * and stores the returned handle.
 */
void rebuild_label_glyphs(ItemMenuPart **parts, char *text) {
    release_menu_part_handle(parts);
    parts[3]->handler = func_8004DC14(text, 0);
}

/* Moves menu selection with left or right buttons and held-button repeat, then updates the cursor object. */
void update_menu_selection_from_input(TextEditorChild *menu) {
    s32 direction = 0;
    s32 buttons;
    s32 repeat_ticks;
    s32 selection;

    if (g_game_work.buttons != 0) {
        if ((g_game_work.pressed_buttons) & 0xC) {
            menu->repeat_ticks = 0;
            buttons = (g_game_work.pressed_buttons);
            if (buttons & 4) {
                direction = -1;
            } else if (buttons & 8) {
                direction = 1;
            }
        } else if (g_game_work.buttons & 0xC) {
            repeat_ticks = menu->repeat_ticks;
            if (repeat_ticks >= 9) {
                menu->repeat_ticks = repeat_ticks - 1;
                buttons = g_game_work.buttons;
                if (buttons & 4) {
                    direction = -1;
                } else if (buttons & 8) {
                    direction = 1;
                }
            } else {
                menu->repeat_ticks = repeat_ticks + 1;
            }
        }

        if (direction != 0) {
            SD_Call(AUDIO_CURSOR_MOVE);
            selection = wrap_text_editor_selection(direction, menu->selection, menu->list_index);
            menu->selection = selection;
            position_text_editor_cursor(menu->parts, selection);
        }
    }
}

/*
 * Moves the selection backward through the item count and applies the resulting index to the
 * linked entry offset.
 */
void move_text_editor_selection_back(ObjectNodeHeader *node) {
    s32 updated_value;
    TextEditorChild *state;

    state = NODE_BODY(node);
    updated_value = wrap_text_editor_selection(-1, state->selection, state->list_index);
    state->selection = updated_value;
    position_text_editor_cursor(state->parts, updated_value);
}

/*
 * Clears the text buffer using the indexed pair limit, rebinds the entry address, and resets both
 * selection and linked entry offset to zero.
 */
void clear_object_buffer_and_state(ObjectNodeHeader *objectAddress)
{
    TextEditorChild *objectState;

    objectState = NODE_BODY(objectAddress);
    memset(objectState->text, 0,
           (text_editor_pair_limits[objectState->list_index] * 2) | 1);
    rebuild_label_glyphs(objectState->parts, objectState->text);
    objectState->selection = 0;
    position_text_editor_cursor(objectState->parts, 0);
}

/*
 * Writes a character pair at the current selection, rebinds the entry address, and advances the
 * selection and linked entry offset.
 */
void write_text_and_advance_selection(ObjectNodeHeader *node, char *text) {
    s32 updatedValue;
    TextEditorChild *state;

    state = NODE_BODY(node);
    write_char_pair((u8 *)state->text, text, state->selection);
    rebuild_label_glyphs(state->parts, state->text);
    updatedValue = wrap_text_editor_selection(1, state->selection, state->list_index);
    state->selection = updatedValue;
    position_text_editor_cursor(state->parts, updatedValue);
}

/*
 * Clears the text buffer using the indexed pair limit, copies the supplied string, and rebinds the
 * current entry address.
 */
void copy_string_to_object_buffer(ObjectNodeHeader *object, char *source) {
    TextEditorChild *textData = NODE_BODY(object);

    memset(textData->text, 0, (text_editor_pair_limits[textData->list_index] << 1) | 1);
    strcpy(textData->text, source);
    rebuild_label_glyphs(textData->parts, textData->text);
}

/* Forward the complete menu object to its update routine. */
void update_text_editor_selection(TextEditorChild *menu) { update_menu_selection_from_input(menu); }

/*
 * Writes the current step scaled by 0x400 to the display block's vertical scale, then advances it and
 * switches to selection updates after step four. Processes menu input each update.
 */
void step_menu_open_animation(TextEditorChild *step) {
    s32 step_value = step->open_step << 10;

    step->display.block->fields.scale_y = step_value;
    step->open_step += 1;
    if (step->open_step >= 5) {
        step->open_step = 0;
        NODE_HEADER(step)->update_callback = update_text_editor_selection;
    }
    update_menu_selection_from_input(step);
}

/* Initializes a selection sprite descriptor, choosing its width from the variant and setting its end bit. */
ColorCommand *initialize_variant_packet(ColorCommand *packet, s32 variant) {
    s32 payload;

    packet->code = 0x28;
    payload = text_editor_packet_payload;
    packet->x = -0x21;
    packet->y = 5;
    packet->color = payload;
    packet->width = (variant == 1) ? 0x42 : 0x5A;
    packet->height = 0x16;
    packet->flags = 0x80;
    return packet;
}

/* Sets the selection marker descriptor's geometry and payload 0x8040F0, preserving flags and setting
   its end bit. */
void set_descriptor_fields_and_flag(ColorCommand *packet)
{
    s32 saved_settings;
    s32 settings;

    saved_settings = 0x8040F0;
    packet->code = 0x28;
    settings = *&saved_settings;
    packet->y = 0x18;
    packet->width = 7;
    packet->x = 0;
    packet->height = 2;
    packet->color = settings;
    packet->flags |= 0x80;
}

/*
 * Calls build_reverse_indexed_chain with the selection widget's part table, menu_selection_chain_indices, 4
 * and returns its result.
 */
S_800491F4 *build_menu_selection_chain(struct ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, menu_selection_chain_indices, 4);
}

/* Copies default display records into a selection widget and sets its position, depth, and flags. */
void copy_display_defaults_to_menu_parts(void *unused, MenuDisplayNode *owner, MenuDisplayBlock *patch_data,
                   StorageVector *aux_data) {
    MenuDisplayBlock *patch_defaults = &display_block_defaults;
    DisplayPositionWords *aux_defaults = &display_vector_defaults;
    s32 *aux_first_word;

    patch_data->words[0] = patch_defaults->words[0];
    aux_first_word = &aux_defaults->unk0;
    patch_data->words[1] = patch_defaults->words[1];
    patch_data->words[2] = patch_defaults->words[2];
    patch_data->words[3] = patch_defaults->words[3];

    aux_data->words.unk0 = *aux_first_word;
    aux_data->words.unk4 = aux_defaults->unk4;
    aux_data->words.unk8 = aux_defaults->unk8;

    owner->block = patch_data;
    owner->vector = aux_data;
    owner->draw_commands = 0;

    owner->block->fields.x = -96;
    owner->block->fields.y = -112;
    owner->block->fields.depth = 0x200;
    owner->block->fields.scale_y = 0;
    owner->block->fields.mode = 4;
}

/*
 * Binds the indexed window record list and the two embedded markers to parts 0-2, resets the cursor
 * offset, and gives part 3 the text's glyphs at 0x68, 0x88.
 */
void initialize_object_destination_fields(TextEditorChild *child, ItemMenuPart **parts)
{
    parts[0]->handler = text_editor_window_record_lists[child->list_index];
    parts[1]->handler = &child->selection_marker;
    position_text_editor_cursor(parts, 0);
    parts[2]->handler = &child->variant_marker;
    parts[3]->handler = func_8004DC14(child->text, 0);
    parts[3]->position->x = 0x68;
    parts[3]->position->y = 0x88;
}

/* Stores the selected type and values, initializes both descriptors, and starts the opening animation. */
void initialize_selection_child_type(TextEditorChild *child, ObjectNodeHeader *parent, s32 type_code, char *text) {
    s32 isType13;

    child->item_category = type_code;
    isType13 = type_code == 0x13;
    child->list_index = isType13;
    initialize_variant_packet(&child->variant_marker, isType13);
    set_descriptor_fields_and_flag(&child->selection_marker);
    child->text = text;
    child->parent = parent;
    NODE_HEADER(child)->update_callback = step_menu_open_animation;
}

/*
 * Initializes object phase data, binds its three embedded owner blocks, and fills the linked
 * destination fields.
 */
void initialize_selection_child_state(TextEditorChild *child, ObjectNodeHeader *parent, s32 type, char *text) {
    initialize_selection_child_type(child, parent, type, text);
    copy_display_defaults_to_menu_parts(child, &child->display, &child->block, &child->vector);
    initialize_object_destination_fields(child, child->parts);
}

/* Allocates four widget entries and links each to the object's copied default display vector. */
s32 allocate_menu_part_handle(TextEditorChild *child)
{
    DisplayPositionWords *initial_pos;
    s32 success = 0;

    if ((*(s32 *)&child->parts = func_80048EE4(&child->part_pool, 4)) != 0) {
        initial_pos = &display_vector_defaults;
        child->part_vector.words.unk0 = initial_pos->unk0;
        child->part_vector.words.unk4 = initial_pos->unk4;
        child->part_vector.words.unk8 = initial_pos->unk8;
        set_menu_part_vectors(child->parts, &child->part_vector, 4);
        success = 1;
    }
    return success;
}

/* Creates a selection menu child with widget data and drawing, marking failed allocations for removal. */
ObjectNodeHeader *create_selection_child_object(ObjectNodeHeader *parent_object, s32 type_code, char *text) {
    ObjectNodeHeader *object;
    TextEditorChild *state;

    object = allocate_flagged_object_node(0);
    state = NODE_BODY(object);
    if (object != 0) {
        if (allocate_menu_part_handle(state) != 0) {
            object->sprite =((u8*)object )  + 0x80;
            state->display.next = (MenuDisplayNode *)build_menu_selection_chain(state->parts); /* the chain builder returns the tail node through the shared selection view */
            initialize_selection_child_state(state, parent_object, type_code, text);
            register_node(object, draw_tinted_node_sprites_scratch);
        } else {
            flag_object_for_removal(state->part_pool);
            object ->flags |= 0x8000;
            object = 0;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return object;
}

/* Flags a nonzero referenced handle for removal and clears the handle word. */
void release_menu_part_handle(ItemMenuPart **parts) {
    void *handle;

    handle = parts[3]->handler;
    if (handle != 0) {
        flag_optional_object_for_removal(handle);
        parts[3]->handler = 0;
    }
}

/*
 * For a nonnull object, releases the referenced handle and display resource, then sets local and
 * global removal flags.
 */
void remove_selection_child_object(ObjectNodeHeader *object)
{
    TextEditorChild *cleanup;

    if (object != 0) {
        cleanup = NODE_BODY(object);
        release_menu_part_handle(cleanup->parts);
        flag_object_for_removal(cleanup->part_pool);
        object->flags |= 0x8000;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}

/* Returns one only for a nonnull object whose word at offset 0x28 is zero. */
u32 has_available_object(ObjectNodeHeader *object) {
    if (object != 0) {
        TextEditorChild *child = NODE_BODY(object);

        if (child->selection == 0) {
            return 1;
        }
    }
    return 0;
}

/* Checks whether six or nine byte pairs contain text other than the default pair or two spaces. */
s32 has_text_editor_content(ObjectNodeHeader *object) {
    s32 byte_count;
    s32 loop_bound;
    u8 compare_space;
    s32 pair_count;
    s32 byte_offset;
    s32 has_content;
    u8 first_byte;
    u8 default_first;
    TextEditorChild *editor;
    const u8 *pair_data;
    const u8 *pair;
    u8 *default_pair;

    has_content = 0;
    if (object != 0) {
        editor = NODE_BODY(object);
        pair_count = 9;
        if (editor->item_category == 0x13) {
            pair_count = 6;
        }
        byte_count = pair_count * 2;
        byte_offset = 0;
        if (has_content < byte_count) {
            default_pair = text_editor_empty_pair;
            compare_space = 0x20;
            loop_bound = byte_count;
            pair_data = (const u8 *)editor->text;
            default_first = text_editor_empty_pair[0];
next_pair:
            pair = pair_data + byte_offset;
            first_byte = pair[0];
            if (first_byte != 0) {
                if (((first_byte != default_first) ||
                     (pair[1] !=
                      default_pair[1])) &&
                    ((first_byte != compare_space) ||
                     (pair[1] != first_byte))) {
                    has_content = 1;
                }
                byte_offset += 2;
                if (byte_offset < loop_bound) {
                    goto next_pair;
                }
            }
        }
    }
    return has_content;
}
