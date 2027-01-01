/* Draw and animate the two party commands and handle the choice between the preview and the behavior panel. */
/* Draw and animate the two party commands and handle the choice between the preview and the behavior panel. */
#include "engine/texture.h"
#include "engine/item.h"
#include "engine/sprite.h"
#include "engine/menu.h"
#include "dungeon/menu_cache.h"
#include "dungeon/menu_cache_selection.h"
#include "engine/util.h"
#include "sdk/libgpu_types.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "slus/menu_count_template.h"
#include "slus.h"
#include "engine/graphics.h"
#include "shared/pad_state.h"
#include "dungeon/menu_cache_party_menu.h"
#include "engine/text.h"

#define PARTY_COMMAND_ROW_COUNT 2

/* CachedSelectionPanel.parts holds a frame, a cursor and paired command row elements. */
enum SelectionPart {
    SELECTION_COUNT_DISPLAY = 0, /* The frame fits the two available commands */
    SELECTION_CURSOR_PART = 1, /* Move the cursor between the previous and selected rows */
    SELECTION_PANEL_BASE = 2, /* The shaded panels behind the command labels start here */
    SELECTION_LEFT_BASE = 4, /* The left decorations for the command rows start here */
    SELECTION_MIDDLE_BASE = 6, /* The middle decorations for the command rows start here */
    SELECTION_TEXT_BASE = 8, /* The command labels start here */
    SELECTION_PART_COUNT = 10, /* Size the part pool and end the command panel draw order */
};

/* Restore the base positions and colors for the two command rows. */
void style_selection_rows(CachedSelectionPanel *panel) {
    s32 index;

    for (index = 0; index < PARTY_COMMAND_ROW_COUNT; index++) {
        panel->parts[index + SELECTION_PANEL_BASE]->position->x = 65;
        panel->parts[index + SELECTION_PANEL_BASE]->position->color.c.r = MENU_ROW_IDLE_RED_GREEN;
        panel->parts[index + SELECTION_PANEL_BASE]->position->color.c.g = MENU_ROW_IDLE_RED_GREEN;
        panel->parts[index + SELECTION_PANEL_BASE]->position->color.c.b = MENU_ROW_IDLE_BLUE;
        panel->parts[index + SELECTION_LEFT_BASE]->position->x = 9;
        panel->parts[index + SELECTION_MIDDLE_BASE]->position->x = 121;
        panel->parts[index + SELECTION_TEXT_BASE]->position->x = 143;
    }
}

/* Move the cursor between rows. Slide the selected command to the right and brighten it while the other fades. */
/* Move the cursor between rows. Slide the selected command to the right and brighten it while the other fades. */
void animate_selection_rows(CachedSelectionPanel *panel) {
    s32 previous_row;
    s32 cursor_offset;
    s32 index;
    s32 slide_offset;

    previous_row = panel->previous_row;
    cursor_offset = (panel->selected_row - previous_row) * (panel->progress << 4) / panel->duration + 10;
    panel->parts[SELECTION_CURSOR_PART]->position->y = previous_row * 16 + cursor_offset;
    for (index = 0; index < PARTY_COMMAND_ROW_COUNT; index++) {
        s32 level = panel->row_highlight[index];

        panel->row_highlight[index] = index == panel->selected_row
                                          ? level + (6 - level) / (panel->duration - panel->progress + 1)
                                          : fade_cached_menu_highlight(level);
        slide_offset = (panel->row_highlight[index] * 8) / 6;
        panel->parts[index + SELECTION_PANEL_BASE]->position->x = slide_offset + 65;
        panel->parts[index + SELECTION_TEXT_BASE]->position->x = slide_offset + 143;
        panel->parts[index + SELECTION_LEFT_BASE]->position->x = slide_offset + 9;
        panel->parts[index + SELECTION_MIDDLE_BASE]->position->x = slide_offset + 121;
        panel->parts[index + SELECTION_PANEL_BASE]->position->color.c.r =
            panel->row_highlight[index] * 4 + MENU_ROW_IDLE_RED_GREEN;
        panel->parts[index + SELECTION_PANEL_BASE]->position->color.c.g =
            panel->row_highlight[index] * 4 + MENU_ROW_IDLE_RED_GREEN;
        panel->parts[index + SELECTION_PANEL_BASE]->position->color.c.b =
            panel->row_highlight[index] * 32 / 6 + MENU_ROW_IDLE_BLUE;
    }
    if (panel->progress < panel->duration) {
        panel->progress++;
    }
}

/* Handle command input and update the animated selection. */
void process_selection_input(CachedSelectionPanel *panel) {
    s32 pressed;
    s32 direction;

    if (g_game_work.controller.held != 0 && panel->enabled != 0) {
        pressed = g_game_work.controller.pressed;
        if (pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            schedule_party_menu_close(panel->owner);
        } else if (pressed & PAD_CROSS) {
            SD_Call(AUDIO_ACCEPT);
            if (panel->selected_row != 0) {
                schedule_party_behavior_panel(panel->owner);
                panel->enabled = 0;
            } else {
                schedule_menu_preview(panel->owner);
                NODE_HEADER(panel)->update_callback = slide_selection_panel_out;
                panel->enabled = 0;
            }
        } else if (g_game_work.controller.held & (PAD_UP | PAD_DOWN)) {
            direction = 0;
            if (pressed & PAD_DOWN) {
                direction = 1;
                panel->repeat_delay = 0;
                panel->duration = 3;
            } else if (pressed & PAD_UP) {
                direction = -1;
                panel->repeat_delay = 0;
                panel->duration = 3;
            } else if (panel->repeat_delay >= 3) {
                s32 held;

                panel->repeat_delay--;
                held = g_game_work.controller.held;
                if (held & PAD_DOWN) {
                    direction = 1;
                    panel->duration = 2;
                } else if (held & PAD_UP) {
                    direction = -1;
                    panel->duration = 2;
                }
            } else {
                panel->repeat_delay++;
            }
            if (direction != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                panel->progress = 0;
                panel->previous_row = panel->selected_row;
                panel->selected_row =
                    advance_index_with_single_wrap(panel->selected_row, direction, PARTY_COMMAND_ROW_COUNT);
            }
        }
    }
    animate_selection_rows(panel);
}

/* Handle steady-state command input and advance the selection. */
void update_selection_panel(CachedSelectionPanel *panel) {
    process_selection_input(panel);
}

/* Slide toward the open position, then install the steady-state callback. */
void open_selection_panel(CachedSelectionPanel *panel) {
    panel->links.display->x += (13 - panel->links.display->x) >> 2;
    if (panel->links.display->x < 16) {
        panel->links.display->x = 16;
        NODE_HEADER(panel)->update_callback = update_selection_panel;
    }
    process_selection_input(panel);
}

/* Slide the panel back toward its initial position. */
void slide_selection_panel_out(CachedSelectionPanel *panel) {
    panel->links.display->x += (179 - panel->links.display->x) >> 2;
    if (panel->links.display->x >= 177) {
        NODE_HEADER(panel)->update_callback = update_selection_panel;
    }
    process_selection_input(panel);
}

/* Give the selection panel's parts their display templates and row packets, and create the two row indicator labels. */
void populate_selection_parts(CachedSelectionPanel *panel) {
    s32 index;

    panel->parts[SELECTION_COUNT_DISPLAY]->handler = get_menu_count_template(PARTY_COMMAND_ROW_COUNT);
    panel->parts[SELECTION_CURSOR_PART]->handler = menu_cursor_template;

    for (index = 0; index < PARTY_COMMAND_ROW_COUNT; index++) {
        panel->parts[index + SELECTION_LEFT_BASE]->handler = cached_selection_row_left_template;
        panel->parts[index + SELECTION_MIDDLE_BASE]->handler = cached_selection_row_middle_template;
        panel->parts[index + SELECTION_PANEL_BASE]->handler = panel->row_packets;
        panel->parts[index + SELECTION_TEXT_BASE]->handler =
            create_label_glyph_entries(cached_selection_row_indicator_texts[index], GLYPH_LABEL_STYLE);
    }
}

/* Copy the shared display defaults and position the closed panel. */
void init_selection_display(CachedSelectionPanel *panel, ItemMenuDisplayLinks *links,
                            MenuDisplayBlock *display, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *display_defaults = &display_block_defaults;
    DisplayPositionWords *position_defaults = &display_vector_defaults;
    s32 *first_position_word = &position_defaults->rotation_xy;

    display->words[0] = display_defaults->words[0];
    display->words[1] = display_defaults->words[1];
    display->words[2] = display_defaults->words[2];
    display->words[3] = display_defaults->words[3];
    position->words.rotation_xy = *first_position_word;
    position->words.rotation_z_offset_x = position_defaults->rotation_z_offset_x;
    position->words.offset_yz = position_defaults->offset_yz;

    links->display = &display->fields;
    links->position = position;
    links->draw_commands = NULL;
    links->display->x = 176;
    links->display->y = -88;
    links->display->depth = 512;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

/* Lay out both rows and initialize the selection transition counters. */
void init_selection_positions(CachedSelectionPanel *panel) {
    s32 index;

    panel->parts[SELECTION_COUNT_DISPLAY]->position->y = 18;
    for (index = 0; index < PARTY_COMMAND_ROW_COUNT; index++) {
        panel->parts[index + SELECTION_TEXT_BASE]->position->x = 142;
        panel->parts[index + SELECTION_TEXT_BASE]->position->y = index * 16 + 130;
        panel->parts[index + SELECTION_LEFT_BASE]->position->x = 9;
        panel->parts[index + SELECTION_LEFT_BASE]->position->y = index * 16 + 10;
        panel->parts[index + SELECTION_MIDDLE_BASE]->position->x = 121;
        panel->parts[index + SELECTION_MIDDLE_BASE]->position->y = index * 16 + 10;
        panel->parts[index + SELECTION_PANEL_BASE]->position->x = 65;
        panel->parts[index + SELECTION_PANEL_BASE]->position->y = index * 16 + 10;
    }
    panel->duration = 1;
    panel->progress = 1;
    style_selection_rows(panel);
}

/* Bind the owner and prime the row graphics at the selected command. */
void prepare_selection_rows(CachedSelectionPanel *panel, ObjectNodeHeader *owner) {
    panel->owner = owner;
    init_selection_panel_packets(panel->row_packets);
    panel->previous_row = panel->selected_row;
    populate_selection_parts(panel);
}

/* Prepare the rows, link the render blocks and lay out the command positions. */
void configure_selection_panel(CachedSelectionPanel *panel, ObjectNodeHeader *owner) {
    prepare_selection_rows(panel, owner);
    init_selection_display(panel, &panel->links, &panel->display, &panel->position);
    init_selection_positions(panel);
}

/* Release both row indicator objects and clear their display slots. */
void release_selection_indicators(CachedSelectionPanel *panel) {
    s32 index;

    for (index = 0; index < PARTY_COMMAND_ROW_COUNT; index++) {
        flag_optional_object_for_removal(panel->parts[index + SELECTION_TEXT_BASE]->handler);
        panel->parts[index + SELECTION_TEXT_BASE]->handler = NULL;
    }
}

/* Flag the panel for removal and release its draw resources. */
void release_selection_panel(ObjectNodeHeader *node) {
    CachedSelectionPanel *panel;
    u16 flags;
    s32 global_flags;

    if (node != NULL) {
        panel = NODE_BODY(node);
        flags = node->flags | NODE_REMOVE;
        global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        node->flags = flags;
        object_flag_block.flags = global_flags;
        release_selection_indicators(panel);
        release_null_terminated_entries(panel->resources);
    }
}

/* Enable the panel when the command owner becomes active again. */
void enable_selection_panel(ObjectNodeHeader *node) {
    if (node != NULL) {
        CachedSelectionPanel *panel = NODE_BODY(node);

        panel->enabled = 1;
    }
}

/* Install the opening update on an existing panel. */
void schedule_selection_panel_open(ObjectNodeHeader *node) {
    if (node != NULL) {
        node->update_callback = open_selection_panel;
    }
}

/* The command panel uses a centered rectangle and ten linked display entries. */
const RECT cached_selection_panel_rectangle = { -56, -8, 112, 16 };
const u8 cached_selection_panel_draw_order[] = { SELECTION_COUNT_DISPLAY, SELECTION_CURSOR_PART, SELECTION_PANEL_BASE, 3,
                                                 SELECTION_LEFT_BASE, 5, SELECTION_MIDDLE_BASE, 7, SELECTION_TEXT_BASE, 9, SELECTION_PART_COUNT };

ItemMenuPart *link_selection_panel_entries(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, cached_selection_panel_draw_order, SELECTION_PART_COUNT);
}

/* Allocate the ten draw parts and their shared command storage. */
s32 prepare_selection_parts(CachedSelectionPanel *panel, s32 count) {
    s32 ready = 0;
    void **resources = panel->resources;

    panel->parts = rebuild_pointer_pool(resources, count, 8);
    if (panel->parts != NULL) {
        panel->row_packets = append_allocated_node_body(resources, 8);
        if (panel->row_packets != NULL) {
            panel->part_vector.words.rotation_xy = display_vector_defaults.rotation_xy;
            panel->part_vector.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
            panel->part_vector.words.offset_yz = display_vector_defaults.offset_yz;
            set_menu_part_vectors(panel->parts, &panel->part_vector, SELECTION_PART_COUNT);
            ready = 1;
        }
    }
    return ready;
}

ObjectNodeHeader *create_party_command_panel(ObjectNodeHeader *owner) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        CachedSelectionPanel *panel = NODE_BODY(node);

        if (prepare_selection_parts(panel, SELECTION_PART_COUNT) != 0) {
            node->sprite = (SpriteFrameState *)&panel->links;
            panel->links.next = link_selection_panel_entries(panel->parts);
            configure_selection_panel(panel, owner);
            NODE_HEADER(panel)->update_callback = open_selection_panel;
            register_node(node, draw_tinted_node_sprites_scratch);
            enable_selection_panel(node);
            return node;
        }
        release_null_terminated_entries(panel->resources);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

void init_selection_panel_packets(struct OutlinedGradientCommands *packets) {
    init_packet_pair_and_gradient(packets, &cached_selection_panel_rectangle);
}
