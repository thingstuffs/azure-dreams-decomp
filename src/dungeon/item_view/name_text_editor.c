/* Selection menu input, widget descriptors, child allocation, and text-content checks. */
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "shared/item_menu.h"
#include "dungeon/menu.h"
#include "dungeon/item_view/name_text_editor.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "shared/pad_state.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "shared/item_ids.h"

enum EditorPart {
    EDITOR_PART_WINDOW = 0, /* The selected window record list supplies the editor background */
    EDITOR_PART_CURSOR = 1, /* The selection underline moves eight pixels for each character position */
    EDITOR_PART_VARIANT = 2, /* Part 2 draws a fixed marker whose width depends on the editor variant */
    EDITOR_PART_TEXT = 3, /* Display the editable text at (104, 136), replacing the glyph handle after edits */
    EDITOR_PART_COUNT = 4, /* Allocate, position and link the four parts of the text editor */
};

/* Sets the x offset of part 1's position to index times eight minus 24. */
void position_text_editor_cursor(ItemMenuPart **parts, s32 index) {
    parts[EDITOR_PART_CURSOR]->position->x = (index * 8) - 24;
}

/* Moves the selection by input_value, wrapping at the pair limit of the list. */
s32 wrap_text_editor_selection(s32 input_value, s32 selection, s32 lookup_index) {
    return advance_index_with_single_wrap(selection, input_value, text_editor_pair_limits[lookup_index]);
}

/*
 * Releases the previous object handle, creates a replacement through create_label_glyph_entries with mode zero,
 * and stores the returned handle.
 */
void rebuild_label_glyphs(ItemMenuPart **parts, char *text) {
    release_menu_part_handle(parts);
    parts[EDITOR_PART_TEXT]->handler = create_label_glyph_entries(text, GLYPH_BASE_STYLE);
}

/* Moves the text cursor back with L1 and forward with R1, repeating while held and wrapping at the ends. */
void update_menu_selection_from_input(TextEditorChild *menu) {
    s32 direction = 0;
    s32 buttons;
    s32 repeat_ticks;
    s32 selection;

    if (g_game_work.controller.held != 0) {
        if (g_game_work.controller.pressed & (PAD_L1 | PAD_R1)) {
            menu->repeat_ticks = 0;
            buttons = g_game_work.controller.pressed;
            if (buttons & PAD_L1) {
                direction = -1;
            } else if (buttons & PAD_R1) {
                direction = 1;
            }
        } else if (g_game_work.controller.held & (PAD_L1 | PAD_R1)) {
            repeat_ticks = menu->repeat_ticks;
            if (repeat_ticks >= 9) {
                menu->repeat_ticks = repeat_ticks - 1;
                buttons = g_game_work.controller.held;
                if (buttons & PAD_L1) {
                    direction = -1;
                } else if (buttons & PAD_R1) {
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

/* Moves the text editor's selection back by one, wrapping around, and places the cursor there. */
void move_text_editor_selection_back(ObjectNodeHeader *node) {
    s32 selection;
    TextEditorChild *editor;

    editor = NODE_BODY(node);
    selection = wrap_text_editor_selection(-1, editor->selection, editor->list_index);
    editor->selection = selection;
    position_text_editor_cursor(editor->parts, selection);
}

/* Clears the edited text, rebuilds its glyphs, and moves the selection and the cursor back to the first character. */
void clear_text_editor_and_reset_cursor(ObjectNodeHeader *objectAddress) {
    TextEditorChild *editor;

    editor = NODE_BODY(objectAddress);
    memset(editor->text, 0,
           (text_editor_pair_limits[editor->list_index] * TEXT_CELL_BYTES) | 1);
    rebuild_label_glyphs(editor->parts, editor->text);
    editor->selection = 0;
    position_text_editor_cursor(editor->parts, 0);
}

/*
 * Writes a character pair into the text at the cursor, rebuilds the label and moves the cursor one place on, wrapping
 * at the limit.
 */
void write_text_and_advance_selection(ObjectNodeHeader *node, char *text) {
    s32 selection;
    TextEditorChild *editor;

    editor = NODE_BODY(node);
    write_char_pair(editor->text, text, editor->selection);
    rebuild_label_glyphs(editor->parts, editor->text);
    selection = wrap_text_editor_selection(1, editor->selection, editor->list_index);
    editor->selection = selection;
    position_text_editor_cursor(editor->parts, selection);
}

/* Replaces the edited text with the given string and rebuilds the label that shows it. */
void set_text_editor_text(ObjectNodeHeader *object, char *source) {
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
void step_menu_open_animation(TextEditorChild *editor) {
    s32 scale_y = editor->open_step << 10;

    editor->display.display->scale_y = scale_y;
    editor->open_step += 1;
    if (editor->open_step >= 5) {
        editor->open_step = 0;
        NODE_HEADER(editor)->update_callback = update_text_editor_selection;
    }
    update_menu_selection_from_input(editor);
}

/* Builds the one flat quad of the text editor's variant marker, wider unless the variant is 1, and ends the command
 * list there. */
ColorCommand *init_variant_packet(ColorCommand *packet, s32 variant) {
    s32 color;

    packet->code = GPU_POLY_F4;
    color = text_editor_variant_marker_color;
    packet->x = -33;
    packet->y = 5;
    packet->color = color;
    packet->width = (variant == EDITOR_FAMILIAR_NAME_LAYOUT) ? 66 : 90;
    packet->height = 22;
    packet->flags = DISPLAY_LAST;
    return packet;
}

/* Sets the selection marker descriptor's geometry and payload 0x8040F0, preserving flags and setting
   its end bit. */
void init_text_editor_cursor_marker(ColorCommand *packet) {
    s32 color_source;
    s32 color;

    color_source = 0x8040F0;
    packet->code = GPU_POLY_F4;
    color = *&color_source;
    packet->y = 24;
    packet->width = 7;
    packet->x = 0;
    packet->height = 2;
    packet->color = color;
    packet->flags |= DISPLAY_LAST;
}

/*
 * Calls build_reverse_indexed_chain with the selection widget's part table, menu_selection_chain_indices, 4
 * and returns its result.
 */
struct ItemMenuPart *build_menu_selection_chain(struct ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, menu_selection_chain_indices, EDITOR_PART_COUNT);
}

/* Sets up a selection widget's display block and vector from the defaults, placed for the text editor and with no
 * height yet, and clears its draw commands. */
void copy_display_defaults_to_menu_parts(void *unused, ItemMenuDisplayLinks *links, MenuDisplayBlock *block,
                                         StorageVector *position) {
    MenuDisplayBlock *block_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 *first_word;

    block->words[0] = block_defaults->words[0];
    first_word = &vector_defaults->rotation_xy;
    block->words[1] = block_defaults->words[1];
    block->words[2] = block_defaults->words[2];
    block->words[3] = block_defaults->words[3];

    position->words.rotation_xy = *first_word;
    position->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    position->words.offset_yz = vector_defaults->offset_yz;

    links->display = &block->fields;
    links->position = position;
    links->draw_commands = NULL;

    links->display->x = -96;
    links->display->y = -112;
    links->display->depth = 512;
    links->display->scale_y = 0;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

/*
 * Binds the indexed window record list and the two embedded markers to parts 0-2, resets the cursor
 * offset, and gives part 3 the text's glyphs at 104, 136.
 */
void init_text_editor_display_parts(TextEditorChild *child, ItemMenuPart **parts) {
    parts[EDITOR_PART_WINDOW]->handler = text_editor_window_record_lists[child->list_index];
    parts[EDITOR_PART_CURSOR]->handler = &child->selection_marker;
    position_text_editor_cursor(parts, 0);
    parts[EDITOR_PART_VARIANT]->handler = &child->variant_marker;
    parts[EDITOR_PART_TEXT]->handler = create_label_glyph_entries(child->text, GLYPH_BASE_STYLE);
    parts[EDITOR_PART_TEXT]->position->x = 104;
    parts[EDITOR_PART_TEXT]->position->y = 136;
}

/* Stores the selected type and values, initializes both descriptors, and starts the opening animation. */
void init_text_editor_child(TextEditorChild *child, ObjectNodeHeader *parent, s32 type_code, char *text) {
    s32 is_familiar;

    child->item_category = type_code;
    is_familiar = type_code == ITEM_KIND_FAMILIAR;
    child->list_index = is_familiar;
    init_variant_packet(&child->variant_marker, is_familiar);
    init_text_editor_cursor_marker(&child->selection_marker);
    child->text = text;
    child->parent = parent;
    NODE_HEADER(child)->update_callback = step_menu_open_animation;
}

/*
 * Starts the text editor child, sets up its display block and vector and fills its parts.
 */
void init_selection_child_state(TextEditorChild *child, ObjectNodeHeader *parent, s32 type, char *text) {
    init_text_editor_child(child, parent, type, text);
    copy_display_defaults_to_menu_parts(child, &child->display, &child->block, &child->vector);
    init_text_editor_display_parts(child, child->parts);
}

/* Allocates four widget entries and links each to the object's copied default display vector. */
s32 alloc_text_editor_parts(TextEditorChild *child) {
    DisplayPositionWords *initial_pos;
    s32 success = 0;

    if ((child->parts = alloc_pointer_pool(&child->part_pool, EDITOR_PART_COUNT)) != NULL) {
        initial_pos = &display_vector_defaults;
        child->part_vector.words.rotation_xy = initial_pos->rotation_xy;
        child->part_vector.words.rotation_z_offset_x = initial_pos->rotation_z_offset_x;
        child->part_vector.words.offset_yz = initial_pos->offset_yz;
        set_menu_part_vectors(child->parts, &child->part_vector, EDITOR_PART_COUNT);
        success = 1;
    }
    return success;
}

/* Creates a selection menu child with widget data and drawing, marking failed allocations for removal. */
ObjectNodeHeader *create_selection_child_object(ObjectNodeHeader *parent_object, s32 type_code, char *text) {
    ObjectNodeHeader *object;
    TextEditorChild *editor;

    object = alloc_flagged_object_node(0);
    editor = NODE_BODY(object);
    if (object != NULL) {
        if (alloc_text_editor_parts(editor) != 0) {
            object->sprite = &editor->display;
            editor->display.next = build_menu_selection_chain(editor->parts);
            init_selection_child_state(editor, parent_object, type_code, text);
            register_node(object, draw_tinted_node_sprites_scratch);
        } else {
            flag_object_for_removal(editor->part_pool);
            object->flags |= NODE_REMOVE;
            object = NULL;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return object;
}

/* Flags a nonzero referenced handle for removal and clears the handle word. */
void release_menu_part_handle(ItemMenuPart **parts) {
    void *handle;

    handle = parts[EDITOR_PART_TEXT]->handler;
    if (handle != NULL) {
        flag_optional_object_for_removal(handle);
        parts[EDITOR_PART_TEXT]->handler = NULL;
    }
}

/*
 * For a nonnull object, releases the referenced handle and display resource, then sets local and
 * global removal flags.
 */
void remove_selection_child_object(ObjectNodeHeader *object) {
    TextEditorChild *editor;

    if (object != NULL) {
        editor = NODE_BODY(object);
        release_menu_part_handle(editor->parts);
        flag_object_for_removal(editor->part_pool);
        object->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Returns 1 if the node exists and its text editor's selection is 0, else 0. */
u32 is_text_editor_cursor_at_start(ObjectNodeHeader *object) {
    if (object != NULL) {
        TextEditorChild *child = NODE_BODY(object);

        if (child->selection == 0) {
            return 1;
        }
    }
    return 0;
}

/* Maximum pair_count examined by has_text_editor_content. */
enum EditorPairLimit {
    EDITOR_FAMILIAR_PAIRS = 6, /* Check the shorter familiar name for nonblank character pairs */
    EDITOR_ITEM_PAIRS = 9, /* Check the regular item name for nonblank character pairs */
};

/* Checks whether six or nine byte pairs contain text other than the default pair or two spaces. */
s32 has_text_editor_content(ObjectNodeHeader *object) {
    s32 has_content = 0;
    TextEditorChild *editor;
    s32 pair_count;
    s32 i;

    if (object != NULL) {
        editor = NODE_BODY(object);
        pair_count = EDITOR_ITEM_PAIRS;
        if (editor->item_category == ITEM_KIND_FAMILIAR) {
            pair_count = EDITOR_FAMILIAR_PAIRS;
        }
        for (i = 0; i < pair_count * TEXT_CELL_BYTES; i += TEXT_CELL_BYTES) {
            if (editor->text[i] == 0) {
                break;
            }
            if ((editor->text[i] != text_editor_empty_pair[0] || editor->text[i + 1] != text_editor_empty_pair[1]) &&
                (editor->text[i] != ' ' || editor->text[i + 1] != ' ')) {
                has_content = 1;
            }
        }
    }
    return has_content;
}
