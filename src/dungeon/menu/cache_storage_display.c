/* List the held item before the floor item when both are present. Let the player select either item or move back to the inventory. */
/* List the held item before the floor item when both are present. Let the player select either item or move back to the inventory. */
#include "shared/dungeon_item_entries.h"
#include "town/shop/shop_window_layout.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_paged.h"
#include "engine/item.h"
#include "engine/util.h"
#include "engine/menu.h"
#include "sdk/libgpu_types.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "shared/item_ids.h"
#include "shared/menu_display.h"
#include "slus.h"
#include "slus/item_menu_primary_page_data.h"
#include "shared/pad_state.h"
#include "engine/text.h"

/* CachedStoragePanel.parts holds the extra item rows and their shared controls. */
enum StoragePanelPart {
    STORAGE_PANEL_FRAME = 0, /* The frame matches the number of extra items */
    STORAGE_PANEL_RECTANGLE = 1, /* Draw the panel packet behind the extra items */
    STORAGE_PANEL_CURSOR = 2, /* The main cursor follows the selected extra item */
    STORAGE_PANEL_SECOND_CURSOR = 3, /* Position the secondary cursor relative to the main cursor */
    STORAGE_PANEL_ICON_BASE = 4, /* The extra item icons start here */
    STORAGE_PANEL_NAME_BASE = 6, /* The styled names of the extra items start here */
    STORAGE_PANEL_LABEL_BASE = 8, /* First label of an amount or a mark */
    STORAGE_PANEL_PREVIOUS_PAGE = 10, /* Show a left arrow when the regular item list has entries */
    STORAGE_PANEL_PART_COUNT = 11, /* Size the extra item pool and stop the draw chain at this index */
};

static const u8 cached_storage_draw_order[] = { STORAGE_PANEL_RECTANGLE, STORAGE_PANEL_SECOND_CURSOR,
                                                STORAGE_PANEL_FRAME, STORAGE_PANEL_ICON_BASE, 5, STORAGE_PANEL_NAME_BASE, 7, STORAGE_PANEL_LABEL_BASE, 9, STORAGE_PANEL_CURSOR, STORAGE_PANEL_PREVIOUS_PAGE, STORAGE_PANEL_PART_COUNT };

const RECT cached_storage_panel_rectangles[] = {
    { -60, -10, 120, 20 },
    { -60, -22, 120, 36 },
};

/* Build the draw chain for the eleven storage-display parts. */
ItemMenuPart *link_storage_display_entries(ItemMenuPart **entries) {
    return build_reverse_indexed_chain(entries, cached_storage_draw_order, STORAGE_PANEL_PART_COUNT);
}

/* Copy the display defaults and set the storage panel position. */
void configure_storage_display_blocks(ItemMenuDisplayLinks *links, MenuDisplayBlock *display,
                                      ItemMenuDisplayPosition *position) {
    s32 *defaults = display_block_defaults.words;
    DisplayPositionWords *vector = &display_vector_defaults;
    s32 head;
    s32 offset = -60;

    display->words[0] = display_block_defaults.words[0];
    display->words[1] = defaults[1];
    display->words[2] = defaults[2];
    head = display_vector_defaults.rotation_xy;
    display->words[3] = defaults[3];
    position->words.rotation_xy = head;
    position->words.rotation_z_offset_x = vector->rotation_z_offset_x;
    position->words.offset_yz = vector->offset_yz;
    links->display = &display->fields;
    links->position = position;
    links->draw_commands = NULL;
    links->display->x = offset;
    links->display->y = offset;
    links->display->depth = 512;
    links->position->position.offset_y = 48;
    links->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

/* Collect the extra items and select the active storage row. */
void init_storage_item_selection(CachedStoragePanel *panel, ObjectNodeHeader *owner) {
    s32 count;

    panel->owner = owner;
    panel->list = NODE_BODY(owner);
    count = 0;
    if (panel->list->held_item != NULL) {
        panel->extra_entries[0] = panel->list->held_item;
        count = 1;
    }
    if (panel->list->floor_entry != NULL) {
        panel->extra_entries[count] = panel->list->floor_entry;
        count++;
    }
    panel->extra_entry_count = count;
    panel->regular_entry_count = panel->list->count - count;
    panel->selected_extra_index = count - (panel->list->count - panel->list->position);
    panel->enabled = 1;
    submit_item_description(panel->extra_entries[panel->selected_extra_index]);
    NODE_HEADER(panel)->update_callback = handle_storage_panel_input;
}

/* Allocate storage parts and give each one the shared position vector. */
s32 prepare_storage_parts(CachedStoragePanel *panel, s32 count) {
    s32 ready = 0;

    panel->parts = rebuild_pointer_pool(panel->resources, count, 8);
    if (panel->parts != NULL) {
        panel->part_common.words.rotation_xy = display_vector_defaults.rotation_xy;
        panel->part_common.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        panel->part_common.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(panel->parts, &panel->part_common, STORAGE_PANEL_PART_COUNT);
        ready = 1;
    }
    return ready;
}

/* Flag the two displayed objects for each extra-item row for removal. */
void release_storage_components(CachedStoragePanel *panel) {
    s32 index;

    for (index = 0; index < panel->extra_entry_count; index++) {
        flag_optional_object_for_removal(panel->parts[index + STORAGE_PANEL_NAME_BASE]->handler);
        flag_optional_object_for_removal(panel->parts[index + STORAGE_PANEL_LABEL_BASE]->handler);
    }
}

/* Try once to reopen the menu pair and return the result; 0 makes the caller try again. */
CachedMenuRetryResult try_storage_panel_reopen(CachedStoragePanel *panel) {
    return (ObjectNodeHeader *)(long)(reopen_menu_pair(panel->owner));
}

void update_storage_panel_resume(CachedStoragePanel *panel) {
    if (panel->resume(panel) != NULL) {
        NODE_HEADER(panel)->update_callback = panel->saved_update;
    }
}

/* Reopen the inventory at the selected page. On failure the retry callback goes on the panel already marked for removal. */
/* Reopen the inventory at the selected page. On failure the retry callback goes on the panel already marked for removal. */
void reopen_display_from_storage_panel(CachedStoragePanel *panel) {
    CachedItemList *list;
    void (*previous_update)(CachedStoragePanel *panel);

    release_menu_pair_active_panel(panel->owner);
    list = panel->list;
    list->page = list->position / ITEM_MENU_PAGE_SIZE;
    if (reopen_menu_pair(panel->owner) == 0) {
        panel->resume = try_storage_panel_reopen;
        previous_update = NODE_HEADER(panel)->update_callback;
        NODE_HEADER(panel)->update_callback = update_storage_panel_resume;
        panel->saved_update = previous_update;
    }
}

/* Advance the cursor stream and fade the indicator before polling buttons. */
void handle_storage_panel_input(CachedStoragePanel *panel) {
    advance_timed_tagged_stream(&panel->cursor);
    fade_color_to_gray(panel->parts[STORAGE_PANEL_PREVIOUS_PAGE], 0);
    poll_storage_panel_input(panel);
}

void locate_storage_cursor(CachedStoragePanel *panel) {
    panel->parts[STORAGE_PANEL_CURSOR]->position->x = -56;
    panel->parts[STORAGE_PANEL_CURSOR]->position->y = panel->selected_extra_index * 16 + 8;
    panel->parts[STORAGE_PANEL_SECOND_CURSOR]->position->x = panel->parts[STORAGE_PANEL_CURSOR]->position->x + 56;
    panel->parts[STORAGE_PANEL_SECOND_CURSOR]->position->y = panel->parts[STORAGE_PANEL_CURSOR]->position->y - 9;
}

/* Sentinel for CachedItemList.position when leaving the extra entries. */
#define CACHED_LIST_NO_POSITION (-1) /* No regular entry is selected */

/* Handle the storage panel's input: Cross confirms, Circle cancels, the directions move through the extra rows or
 * back to the item pages. */
void poll_storage_panel_input(CachedStoragePanel *panel) {
    GameWork *input;
    s32 delta;
    s32 selection;
    s32 regular_count;

    input = &g_game_work;
    delta = 0;
    if (input->controller.held && panel->enabled) {
        if (input->controller.pressed & PAD_CROSS) {
            if (!is_familiar_item(panel->extra_entries[panel->selected_extra_index])) {
                SD_Call(AUDIO_ACCEPT);
            }
            confirm_storage_selection(panel);
        } else if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            cancel_storage_selection(panel);
        } else if (input->controller.held & PAD_DIRECTIONS) {
            if (input->controller.pressed & PAD_DIRECTIONS) {
                panel->repeat_ticks = 0;
                if (input->controller.pressed & PAD_LEFT) {
                    delta = -5;
                } else if (input->controller.pressed & PAD_RIGHT) {
                    delta = 5;
                } else if (input->controller.pressed & PAD_UP) {
                    delta = -1;
                } else if (input->controller.pressed & PAD_DOWN) {
                    delta = 1;
                }
            } else if (panel->repeat_ticks >= 5) {
                if (input->controller.held & PAD_LEFT) {
                    delta = -5;
                } else if (input->controller.held & PAD_RIGHT) {
                    delta = 5;
                } else if (input->controller.held & PAD_UP) {
                    delta = -1;
                } else if (input->controller.held & PAD_DOWN) {
                    delta = 1;
                }
                panel->repeat_ticks--;
            } else {
                panel->repeat_ticks++;
                return;
            }
            selection = advance_index_with_directional_clamp(panel->list->position, delta, panel->list->count);
            if (selection != panel->list->position) {
                regular_count = panel->regular_entry_count;
                if (selection >= regular_count) {
                    SD_Call(AUDIO_CURSOR_MOVE);
                    panel->list->position = selection;
                    panel->selected_extra_index = selection - panel->regular_entry_count;
                    locate_storage_cursor(panel);
                    submit_item_description(panel->extra_entries[panel->selected_extra_index]);
                } else {
                    if (regular_count != 0) {
                        if (delta < -1) {
                            panel->list->position = ((regular_count - 1) / 5) * 5;
                        } else {
                            panel->list->position = selection;
                        }
                    } else {
                        panel->list->position = CACHED_LIST_NO_POSITION;
                    }
                    SD_Call(AUDIO_CURSOR_MOVE);
                    reopen_display_from_storage_panel(panel);
                }
            }
        }
    }
}

/* Build the panel for the short or tall display and mark its closing command. */
void init_storage_rectangle(PanelRectangleCommands *packet, s32 height_index) {
    build_panel_rectangle_packets(packet->slots, &cached_storage_panel_rectangles[height_index]);
    packet->slots[PANEL_RECT_END_MODE_SLOT].mode.flags |= DISPLAY_LAST;
}

/* When choosing a second item, unmark the first and return to the list. Otherwise close the menu pair. */
/* When choosing a second item, unmark the first and return to the list. Otherwise close the menu pair. */
void cancel_storage_selection(CachedStoragePanel *panel) {
    CachedItemList *list = panel->list;

    if (list->selecting_second_item == 0) {
        schedule_menu_pair_close(panel->owner);
    } else {
        list->selecting_second_item = 0;
        selected_item_record_alias.subject.item->flags &= ~ITEM_MARKED;
        selected_item_record_alias.subject.item = NULL;
        selected_item_record_alias.request = MENU_REQUEST_NONE;
        refresh_storage_panel(panel);
    }
}

/* Use a fixed cursor while choosing a second item and the animated cursor for ordinary selection. */
/* Use a fixed cursor while choosing a second item and the animated cursor for ordinary selection. */
void refresh_storage_cursor(CachedStoragePanel *panel) {
    if (panel->extra_entry_count != 0) {
        if (panel->list->selecting_second_item == 0) {
            init_scaled_entry_cursor(&panel->cursor, &shop_cursor_template,
                                     &panel->parts[STORAGE_PANEL_CURSOR]->handler);
        } else {
            panel->cursor.output = NULL;
            panel->parts[STORAGE_PANEL_CURSOR]->handler = cached_fixed_cursor;
        }
    }
}

/* Replace the item names. Give a marked item the highlight style if it asks for a second item. */
/* Replace the item names. Give a marked item the highlight style if it asks for a second item. */
void populate_storage_panel_rows(CachedStoragePanel *panel) {
    s32 index = 0;

    if (panel->extra_entry_count > 0) {
        ItemCategory *categories = itemCategoryTable;

        do {
            s32 mode;
            const char *text = get_item_label_and_text_style(panel->extra_entries[index], &mode);
            DungeonItemEntry *item = panel->extra_entries[index];
            const ItemRecord *records = categories[item->kind].records.full;

            if ((records[item->subtype].flags & ITEM_ASKS_SECOND_ITEM) && (item->flags & ITEM_MARKED)) {
                mode = GLYPH_MARKED_STYLE;
            }
            flag_optional_object_for_removal(panel->parts[index + STORAGE_PANEL_NAME_BASE]->handler);
            panel->parts[index + STORAGE_PANEL_NAME_BASE]->handler = create_label_glyph_entries(text, mode);
            index++;
        } while (index < panel->extra_entry_count);
    }
}

/* The height_index argument of init_storage_rectangle selects a cached_storage_panel_rectangles entry. */
enum StorageRectangle {
    STORAGE_RECT_ONE_ROW = 0, /* Draw the short background for one extra item */
    STORAGE_RECT_TWO_ROWS = 1, /* Draw the tall background for two extra items */
};

/* Lay out the storage frame and its extra item rows. */
void init_storage_parts(CachedStoragePanel *panel) {
    s32 index;

    if (panel->extra_entry_count == 1) {
        panel->parts[STORAGE_PANEL_FRAME]->handler = cached_storage_one_row_frame;
        init_storage_rectangle(&panel->packet, STORAGE_RECT_ONE_ROW);
        panel->parts[STORAGE_PANEL_PREVIOUS_PAGE]->position->y = 16;
        panel->parts[STORAGE_PANEL_RECTANGLE]->position->y = 15;
    } else {
        panel->parts[STORAGE_PANEL_FRAME]->handler = cached_storage_two_row_frame;
        init_storage_rectangle(&panel->packet, STORAGE_RECT_TWO_ROWS);
        panel->parts[STORAGE_PANEL_PREVIOUS_PAGE]->position->y = 24;
        panel->parts[STORAGE_PANEL_RECTANGLE]->position->y = 27;
    }
    panel->parts[STORAGE_PANEL_RECTANGLE]->handler = &panel->packet;
    panel->parts[STORAGE_PANEL_SECOND_CURSOR]->handler = cached_item_secondary_cursor;
    if (panel->regular_entry_count != 0) {
        panel->parts[STORAGE_PANEL_PREVIOUS_PAGE]->handler = menu_left_marker_commands;
    }
    refresh_storage_cursor(panel);
    locate_storage_cursor(panel);
    index = 0;
    if (index < panel->extra_entry_count) {
        s32 label_y = 136;

        do {
            s32 glyph_style;
            const char *text;

            panel->parts[index + STORAGE_PANEL_ICON_BASE]->handler = get_item_icon(
                panel->extra_entries[index]->kind, panel->extra_entries[index]->subtype);
            text = get_item_label_and_text_style(panel->extra_entries[index], &glyph_style);
            panel->parts[index + STORAGE_PANEL_NAME_BASE]->handler = create_label_glyph_entries(text, glyph_style);
            if (panel->extra_entries[index]->kind != ITEM_KIND_FAMILIAR &&
                get_dungeon_item_identification_flags(panel->extra_entries[index]) == 0) {
                panel->parts[index + STORAGE_PANEL_LABEL_BASE]->handler =
                    create_item_label(panel->extra_entries[index]);
            }
            panel->parts[index + STORAGE_PANEL_NAME_BASE]->position->x = 96;
            panel->parts[index + STORAGE_PANEL_NAME_BASE]->position->y = label_y;
            panel->parts[index + STORAGE_PANEL_ICON_BASE]->position->x = -48;
            panel->parts[index + STORAGE_PANEL_ICON_BASE]->position->y = index * 16 + 22;
            panel->parts[index + STORAGE_PANEL_LABEL_BASE]->position->x = 88;
            panel->parts[index + STORAGE_PANEL_LABEL_BASE]->position->y = label_y;
            index++;
            label_y += 16;
        } while (index < panel->extra_entry_count);
    }
    populate_storage_panel_rows(panel);
    panel->parts[STORAGE_PANEL_PREVIOUS_PAGE]->position->x = -64;
}

ObjectNodeHeader *create_held_and_floor_item_panel(ObjectNodeHeader *owner) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        CachedStoragePanel *panel = NODE_BODY(node);

        if (prepare_storage_parts(panel, STORAGE_PANEL_PART_COUNT) != 0) {
            node->sprite = (SpriteFrameState *)&panel->links;
            configure_storage_panel(panel, owner);
            panel->links.next = link_storage_display_entries(panel->parts);
            register_node(node, draw_tinted_node_sprites_scratch);
            return node;
        }
        release_null_terminated_entries(panel->resources);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

CachedMenuRetryResult open_storage_selection_action(CachedStoragePanel *panel) {
    CachedItemList *list = panel->list;

    panel->enabled = 0;
    return open_paged_item_menu_with_source(
        panel->owner, list->position, 0, -180, -128, panel->extra_entries[panel->selected_extra_index],
        panel->selected_extra_index == 0 && panel->list->held_item ? PAGED_SOURCE_HELD : PAGED_SOURCE_FLOOR);
}

/* Open the item commands, retrying on later updates if needed. For a second item, record the choice, unmark the first item and close the menus. */
/* Open the item commands, retrying on later updates if needed. For a second item, record the choice, unmark the first item and close the menus. */
void confirm_storage_selection(CachedStoragePanel *panel) {
    if (panel->list->selecting_second_item == 0) {
        if (open_storage_selection_action(panel) == NULL) {
            void (*previous_update)(CachedStoragePanel *panel);

            panel->resume = open_storage_selection_action;
            previous_update = NODE_HEADER(panel)->update_callback;
            NODE_HEADER(panel)->update_callback = update_storage_panel_resume;
            panel->saved_update = previous_update;
        }
    } else {
        DungeonMenuItemSelection *selection = &selected_item_record_alias;
        DungeonItemEntry *selected = selection->subject.item;

        selection->secondary_item = panel->extra_entries[panel->selected_extra_index];
        selected->flags &= ~ITEM_MARKED;
        finish_menu_pair_cleanup(panel->owner);
    }
}

void configure_storage_panel(CachedStoragePanel *panel, ObjectNodeHeader *owner) {
    init_storage_item_selection(panel, owner);
    configure_storage_display_blocks(&panel->links, &panel->display, &panel->position);
    init_storage_parts(panel);
}
