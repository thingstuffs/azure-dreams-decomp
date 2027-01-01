/* Show the inventory in two columns and handle paging, sorting and selection of a second item. */
/* Show the inventory in two columns and handle paging, sorting and selection of a second item. */
#include "shared/dungeon_item_entries.h"
#include "shared/menu_display.h"
#include "town/shop/shop_window_layout.h"
#include "town/data.h"
#include "engine/texture.h"
#include "dungeon/menu_cache.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "dungeon/menu_cache_paged.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/util.h"
#include "sdk/libgpu_types.h"
#include "shared/audio_commands.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/item_ids.h"
#include "slus.h"
#include "slus/card_selection_display_data.h"
#include "slus/item_menu_primary_page_data.h"
#include "engine/menu/category_sort.h"
#include "town/shop/item.h"
#include "town/shop/position.h"
#include "engine/graphics.h"
#include "shared/pad_state.h"
#include "engine/text.h"

static const u8 cached_item_marker_parts[4] = { ITEM_PART_R2_MARKER, ITEM_PART_L2_MARKER };

const RECT cached_item_panel_rectangle = { 194, 6, 126, 86 };

/* Fill the ten label slots from the current page. */
void populate_item_labels(ItemMenuPart **parts, MenuPanelState *display) {
    ItemMenuPart **output_slot;
    DungeonItemEntry *entry;
    s32 entry_index;
    s32 slot;

    slot = ITEM_PART_LABEL_BASE;
    output_slot = &parts[ITEM_PART_LABEL_BASE];
    entry_index = display->list->page * ITEM_MENU_PAGE_SIZE;
    while (1) {
        slot++;
        if (entry_index >= display->visible_count) {
            break;
        }
        entry = display->list->entries[entry_index];
        entry_index++;
        (*output_slot)->handler = create_item_label(entry);
        output_slot++;
        if (slot >= ITEM_PART_R2_MARKER) {
            break;
        }
    }
}

/* Place both cursors on the selected slot in the two-column grid. */
void position_item_cursors(MenuPanelState *display) {
    s32 slot;
    s32 column;

    slot = display->list->position % ITEM_MENU_PAGE_SIZE;
    column = slot / 5;
    display->parts[ITEM_PART_CURSOR]->position->x = (column << 7) - 56;
    display->parts[ITEM_PART_CURSOR]->position->y = ((slot - column * 5) << 4) + 8;
    display->parts[ITEM_PART_SECOND_CURSOR]->position->x = display->parts[ITEM_PART_CURSOR]->position->x + 56;
    display->parts[ITEM_PART_SECOND_CURSOR]->position->y = display->parts[ITEM_PART_CURSOR]->position->y - 9;
}

/* Draw the current page icons and clear any unused slots. */
void populate_item_icons(MenuPanelState *display) {
    s32 entry_index;
    s32 slot_index;
    DungeonItemEntry *entry;
    void *icon;

    entry_index = display->list->page * ITEM_MENU_PAGE_SIZE;
    slot_index = ITEM_PART_ICON_BASE;
    while (1) {
        if (entry_index >= display->visible_count) {
            break;
        }
        entry = display->list->entries[entry_index];
        icon = get_item_icon(entry->kind, entry->subtype);
        entry_index++;
        display->parts[slot_index]->handler = icon;
        slot_index++;
        if (slot_index >= ITEM_PART_NAME_BASE) {
            break;
        }
    }
    while (slot_index < ITEM_PART_NAME_BASE) {
        display->parts[slot_index]->handler = NULL;
        slot_index++;
    }
}

/* Refresh the icons, page arrows, names, labels and familiar markers for the current page. */
void refresh_item_page(MenuPanelState *display) {
    populate_item_icons(display);
    update_item_page_turn_indicators(display);
    populate_item_page_text(display);
    populate_item_labels(display->parts, display);
    mark_assigned_familiars_on_item_page(display->parts, display);
}

/* Refreshes the item page, including its labels and familiar markers, then shows the selected item's description. */
void redraw_item_selection(MenuPanelState *display) {
    refresh_item_cursor_pair(display);
    populate_item_icons(display);
    populate_item_page_text(display);
    update_item_page_turn_indicators(display);
    populate_item_labels(display->parts, display);
    mark_assigned_familiars_on_item_page(display->parts, display);
    submit_item_description(display->list->entries[display->list->position]);
}

/* Attach the owning list and set the visible range before opening the display. */
void init_item_list_panel(MenuPanelState *display, ObjectNodeHeader *owner) {
    s32 count;

    display->owner = owner;
    display->list = NODE_BODY(owner);
    display->enabled = 1;
    count = display->list->count - display->list->excluded_count;
    display->visible_count = count;
    if (count != 0) {
        display->last_visible_page = (count - 1) / ITEM_MENU_PAGE_SIZE;
    }
    NODE_HEADER(display)->update_callback = update_menu_panel_scale;
}

/* Initialize the request and attach its display blocks and parts. */
void configure_item_display(MenuPanelState *display, ObjectNodeHeader *owner) {
    init_item_list_panel(display, owner);
    init_item_menu_linked_blocks(&display->links, &display->display, &display->display_position);
    init_item_parts(display);
}

/* Allocate the display parts and assign their common position data. */
s32 prepare_item_parts(MenuPanelState *display, s32 count) {
    s32 ready = 0;

    display->parts = rebuild_pointer_pool(display->part_resources, count, 12);
    if (display->parts != NULL) {
        display->part_common.words.rotation_xy = display_vector_defaults.rotation_xy;
        display->part_common.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        display->part_common.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(display->parts, &display->part_common, ITEM_PART_COUNT);
        ready = 1;
    }
    return ready;
}

/* Initialize the entry render packets and position each group. */
void init_item_parts(MenuPanelState *panel) {
    s32 slot_index;

    for (slot_index = 0; slot_index < ITEM_PART_LEFT_PANEL; slot_index++) {
        panel->parts[slot_index]->handler = item_menu_slot_draw_commands;
        panel->parts[slot_index]->position->x = slot_index << 7;
    }

    init_item_menu_panel_rectangle(&panel->panel);

    for (slot_index = ITEM_PART_LEFT_PANEL; slot_index < ITEM_PART_CURSOR; slot_index++) {
        panel->parts[slot_index]->handler = &panel->panel;
        panel->parts[slot_index]->position->x = (slot_index - ITEM_PART_LEFT_PANEL) << 7;
    }

    position_item_cursors(panel);
    layout_item_menu_upper_pair_columns(panel->parts);
    layout_item_menu_lower_item_columns(panel->parts);
    position_item_menu_side_indicators(panel->parts);
    layout_item_menu_lower_pair_columns(panel->parts);
    redraw_item_selection(panel);
}

/* Start the display in its open state and install its steady-state update. */
ObjectNodeHeader *create_open_item_display(ObjectNodeHeader *owner) {
    ObjectNodeHeader *object;
    MenuPanelState *display;

    object = create_item_display(owner);
    if (object != NULL) {
        display = NODE_BODY(object);
        object->update_callback = update_item_panel_and_poll_input;
        display->links.display->scale_y = ONE;
    }
    return object;
}

/* Release an item display's parts and labels, mark it for removal and return null for the caller to store. */
ObjectNodeHeader *release_item_display(ObjectNodeHeader *node) {
    MenuPanelState *panel;

    if (node != NULL) {
        panel = NODE_BODY(node);
        release_null_terminated_entries(panel->part_resources);
        clear_item_menu_entry_groups(panel->parts);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

/* Restore the current page and re-enable item selection. */
void resume_item_display(ObjectNodeHeader *node) {
    MenuPanelState *panel = NODE_BODY(node);
    CachedItemList *list = panel->list;

    list->page = list->position / ITEM_MENU_PAGE_SIZE;
    position_item_cursors(panel);
    refresh_item_cursor_graphics(panel);
    refresh_item_page(panel);
    panel->enabled = 1;
}

void refresh_item_cursor_graphics(MenuPanelState *panel) {
    if (panel->visible_count != 0) {
        if (panel->list->selecting_second_item == 0) {
            init_scaled_entry_cursor(&panel->cursor, &shop_cursor_template,
                                     &panel->parts[ITEM_PART_CURSOR]->handler);
        } else {
            panel->cursor.output = NULL;
            panel->parts[ITEM_PART_CURSOR]->handler = cached_fixed_cursor;
        }
    }
}

void refresh_item_cursor_pair(MenuPanelState *panel) {
    if (panel->visible_count != 0) {
        refresh_item_cursor_graphics(panel);
        panel->parts[ITEM_PART_SECOND_CURSOR]->handler = cached_item_secondary_cursor;
    }
}

void populate_item_page_text(MenuPanelState *display) {
    s32 index;
    s32 part = ITEM_PART_NAME_BASE;
    ItemCategory *categories;

    clear_item_menu_entry_groups(display->parts);
    index = display->list->page * ITEM_MENU_PAGE_SIZE;
    categories = itemCategoryTable;
    do {
        s32 glyph_style;
        DungeonItemEntry *entry;
        const char *text;

        if (index >= display->visible_count) {
            break;
        }
        text = get_item_label_and_text_style(display->list->entries[index], &glyph_style);
        entry = display->list->entries[index];
        if ((categories[entry->kind].records.full[entry->subtype].flags & ITEM_ASKS_SECOND_ITEM) &&
            (entry->flags & ITEM_MARKED)) {
            glyph_style = GLYPH_MARKED_STYLE;
        }
        index++;
        display->parts[part]->handler = create_label_glyph_entries(text, glyph_style);
        part++;
    } while (part < ITEM_PART_LABEL_BASE);
}

void update_item_page_turn_indicators(MenuPanelState *display) {
    display->parts[ITEM_PART_PREVIOUS_PAGE]->handler = display->list->page > 0 ? menu_left_marker_commands : NULL;
    display->parts[ITEM_PART_NEXT_PAGE]->handler =
        display->list->page < display->list->last_page ? menu_right_marker_commands : NULL;
}

void mark_assigned_familiars_on_item_page(ItemMenuPart **parts, MenuPanelState *display) {
    s32 page_slot;
    s32 index;

    parts[ITEM_PART_R2_MARKER]->handler = NULL;
    parts[ITEM_PART_L2_MARKER]->handler = NULL;
    index = display->list->page * ITEM_MENU_PAGE_SIZE;
    for (page_slot = 0; page_slot < ITEM_MENU_PAGE_SIZE; page_slot++) {
        DungeonItemEntry *entry;
        s32 slot;

        if (index >= display->visible_count) {
            break;
        }
        entry = display->list->entries[index];
        if (entry->kind == ITEM_KIND_FAMILIAR && (entry->flags & ITEM_IN_USE)) {
            slot = get_menu_actor_index(get_familiar_item_actor(entry));
            if (slot != MENU_ACTOR_NO_FAMILIAR_SLOT) {
                SpritePartCommand *marker = get_assigned_familiar_marker(slot);

                parts[cached_item_marker_parts[slot]]->handler = marker;
                parts[cached_item_marker_parts[slot]]->position->x = (page_slot / 5) * 128 + 56;
                parts[cached_item_marker_parts[slot]]->position->y = (page_slot % 5) * 16 + 22;
            }
        }
        index++;
    }
}

CachedMenuRetryResult retry_item_pair_open(MenuPanelState *display) {
    return (ObjectNodeHeader *)(long)(reopen_menu_pair(display->owner));
}

/* Cancel closes the menu unless a second item is being chosen. In that case clear the first item's mark and return to ordinary selection. */
/* Cancel closes the menu unless a second item is being chosen. In that case clear the first item's mark and return to ordinary selection. */
void cancel_item_selection(MenuPanelState *display) {
    CachedItemList *list = display->list;

    if (list->selecting_second_item == 0) {
        schedule_menu_pair_close(display->owner);
    } else {
        list->selecting_second_item = 0;
        selected_item_record_alias.subject.item->flags &= ~ITEM_MARKED;
        selected_item_record_alias.subject.item = NULL;
        selected_item_record_alias.request = MENU_REQUEST_NONE;
        refresh_item_cursor_graphics(display);
        refresh_item_page(display);
    }
}

ObjectNodeHeader *create_item_display(ObjectNodeHeader *owner) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        MenuPanelState *display = NODE_BODY(node);

        if (prepare_item_parts(display, ITEM_PART_COUNT) != 0) {
            node->sprite = (SpriteFrameState *)&display->links;
            configure_item_display(display, owner);
            display->links.next = link_item_display_entries(display->parts);
            register_node(node, draw_tinted_node_sprites_scratch);
            return node;
        }
        release_null_terminated_entries(display->part_resources);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

CachedMenuRetryResult open_item_display_selection_action(MenuPanelState *display) {
    s32 page_slot = display->list->position % ITEM_MENU_PAGE_SIZE;
    s32 column = page_slot / 5;
    s32 x = column != 0 ? 40 : -180;
    s32 y = (page_slot - column * 5) * 24 - 128;

    display->enabled = 0;
    return open_paged_item_menu(display->owner, display->list->position,
                                0, x, y, display->list->entries[display->list->position]);
}

void update_item_display_resume(MenuPanelState *display) {
    if (display->resume(display) != NULL) {
        NODE_HEADER(display)->update_callback = display->saved_update;
    }
}

/* Open the action list, retrying if necessary. A second choice instead supplies the target item and closes the menus. */
/* Open the action list, retrying if necessary. A second choice instead supplies the target item and closes the menus. */
void confirm_item_selection(MenuPanelState *display) {
    CachedItemList *list = display->list;

    if (list->selecting_second_item == 0) {
        if (open_item_display_selection_action(display) == NULL) {
            void (*previous_update)(MenuPanelState *display);

            display->resume = open_item_display_selection_action;
            previous_update = NODE_HEADER(display)->update_callback;
            NODE_HEADER(display)->update_callback = update_item_display_resume;
            display->saved_update = previous_update;
        }
    } else {
        DungeonMenuItemSelection *selection = &selected_item_record_alias;
        DungeonItemEntry *next = list->entries[list->position];
        DungeonItemEntry *selected = selection->subject.item;

        selection->secondary_item = next;
        selected->flags &= ~ITEM_MARKED;
        finish_menu_pair_cleanup(display->owner);
    }
}

void poll_item_display_input(MenuPanelState *display) {
    GameWork *input = &g_game_work;
    s32 step_or_position = 0;
    s32 page;

    if (input->controller.held != 0 && display->enabled != 0) {
        if (display->visible_count == 0 && (input->controller.pressed & PAD_CIRCLE)) {
            SD_Call(AUDIO_CANCEL);
            cancel_item_selection(display);
        }

        if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            cancel_item_selection(display);
        } else if (input->controller.pressed & PAD_CROSS) {
            if (display->visible_count != 0) {
                SD_Call(AUDIO_ACCEPT);
                confirm_item_selection(display);
            }
        } else if (input->controller.pressed & PAD_TRIANGLE) {
            if (display->visible_count != 0) {
                SD_Call(AUDIO_MENU_CONFIRM);
                sort_entries_by_category(GAME_STATE->item_list);
                refresh_item_page(display);
                submit_item_description(display->list->entries[display->list->position]);
            }
        } else if (input->controller.held & PAD_DIRECTIONS) {
            if (input->controller.pressed & PAD_DIRECTIONS) {
                display->repeat_delay = 0;
                if (input->controller.pressed & PAD_LEFT) {
                    step_or_position = -5;
                } else if (input->controller.pressed & PAD_RIGHT) {
                    step_or_position = 5;
                } else if (input->controller.pressed & PAD_UP) {
                    step_or_position = -1;
                } else if (input->controller.pressed & PAD_DOWN) {
                    step_or_position = 1;
                }
            } else if (display->repeat_delay >= 5) {
                if (input->controller.held & PAD_LEFT) {
                    step_or_position = -5;
                } else if (input->controller.held & PAD_RIGHT) {
                    step_or_position = 5;
                } else if (input->controller.held & PAD_UP) {
                    step_or_position = -1;
                } else if (input->controller.held & PAD_DOWN) {
                    step_or_position = 1;
                }
                display->repeat_delay--;
            } else {
                display->repeat_delay++;
                return;
            }

            step_or_position =
                advance_index_with_directional_clamp(display->list->position, step_or_position, display->list->count);
            if ((step_or_position >= display->visible_count &&
                 display->list->position / ITEM_MENU_PAGE_SIZE == display->last_visible_page) ||
                display->visible_count == 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                display->list->position = display->visible_count;
                release_menu_pair_active_panel(display->owner);
                if (reopen_menu_pair(display->owner) == 0) {
                    void (*previous_update)(MenuPanelState *display);

                    display->resume = retry_item_pair_open;
                    previous_update = NODE_HEADER(display)->update_callback;
                    NODE_HEADER(display)->update_callback = update_item_display_resume;
                    display->saved_update = previous_update;
                }
            } else {
                step_or_position = advance_index_with_directional_clamp(step_or_position, 0, display->visible_count);
                if (step_or_position != display->list->position) {
                    SD_Call(AUDIO_CURSOR_MOVE);
                    display->list->position = step_or_position;
                    page = display->list->position / ITEM_MENU_PAGE_SIZE;
                    position_item_cursors(display);
                    submit_item_description(display->list->entries[display->list->position]);
                    if (page != display->list->page) {
                        display->list->page = page;
                        refresh_item_page(display);
                    }
                }
            }
        }
    }
}
