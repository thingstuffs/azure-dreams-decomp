/* Display the actions for an item. Record the chosen action for the player or open the next menu. */
/* Display the actions for an item. Record the chosen action for the player or open the next menu. */
#include "shared/dungeon_item_entries.h"
#include "town.h"
#include "town/menu/motion.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/texture.h"
#include "engine/sprite.h"
#include "engine/util.h"
#include "dungeon/menu_cache.h"
#include "dungeon/menu_cache_paged.h"
#include "engine/node/allocation.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "dungeon/menu_cache_fusion.h"
#include "dungeon/menu_cache_linked_actor.h"
#include "dungeon/menu_cache_party_menu.h"
#include "dungeon/menu_cache_selection.h"
#include "shared/item_ids.h"
#include "shared/menu_display.h"
#include "town/shop/item.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "slus.h"
#include "engine/graphics.h"
#include "shared/pad_state.h"
#include "engine/text.h"

#define PAGED_OWNER_COUNT 3
#define PAGED_ACTION_COUNT 19
#define PAGED_RESOURCE_SLOTS 8

/* Call the action for the selected row and return its completion result. */
s32 dispatch_paged_menu_action(CachedPagedMenu *menu) {
    return cached_paged_menu_actions[menu->entry_ids[menu->motion.selected_row]](menu);
}

/* Close the paged menu when the selected action completes. */
void run_paged_menu_action(CachedPagedMenu *menu) {
    if (dispatch_paged_menu_action(menu) != 0) {
        release_paged_menu(menu);
    }
}

/* Reset the colors of the rows' background bars and the horizontal positions of the visible row parts. */
void style_paged_rows(CachedPagedMenu *menu) {
    s32 index;

    index = 0;
    if (menu->motion.entry_count > 0) {
        do {
            menu->parts[ITEM_ROW_PANEL + index]->position->x = 52;
            menu->parts[ITEM_ROW_PANEL + index]->position->color.c.r = MENU_ROW_IDLE_RED_GREEN;
            menu->parts[ITEM_ROW_PANEL + index]->position->color.c.g = MENU_ROW_IDLE_RED_GREEN;
            menu->parts[ITEM_ROW_PANEL + index]->position->color.c.b = MENU_ROW_IDLE_BLUE;
            menu->parts[ITEM_ROW_LEFT + index]->position->x = 9;
            menu->parts[ITEM_ROW_MIDDLE + index]->position->x = 97;
            menu->parts[ITEM_ROW_TEXT + index]->position->x = 143;
            index++;
        } while (index < menu->motion.entry_count);
    }
}

/* Release row objects and display resources, then flag the menu for removal. */
void release_paged_menu(CachedPagedMenu *menu) {
    if (menu != NULL) {
        remove_item_menu_entry_objects(menu->parts, menu->motion.entry_count);
        release_null_terminated_entries(menu->resources);
        NODE_MARK_REMOVE(menu);
    }
}

/* The creator selects one of three owner workflows before enabling the menu. */
typedef void (*CachedPagedOwnerAction)(ObjectNodeHeader *owner);
typedef ObjectNodeHeader *(*CachedPagedOwnerRelease)(ObjectNodeHeader *owner);

static CachedPagedOwnerAction close_paged_owner[PAGED_OWNER_COUNT] = {
    finish_menu_pair_cleanup,
    schedule_familiar_prompt_cleanup,
    finish_menu_pair_cleanup,
};
static CachedPagedOwnerAction resume_paged_owner[PAGED_OWNER_COUNT] = {
    resume_menu_pair_panel,
    enable_familiar_prompt_flow_input,
    resume_menu_pair_panel,
};
static CachedPagedOwnerRelease release_paged_owner[PAGED_OWNER_COUNT] = {
    release_menu_pair_node,
    release_familiar_prompt_owner,
    release_action_node,
};

void dispatch_paged_owner_resume(CachedPagedMenu *menu) {
    CachedPagedOwnerAction callbacks[PAGED_OWNER_COUNT] = {
        resume_menu_pair_for_second_item,
        enable_familiar_prompt_flow_input,
        resume_menu_pair_for_second_item,
    };

    callbacks[menu->owner_action](menu->owner);
}

void close_paged_menu_owner(CachedPagedMenu *menu) {
    close_paged_owner[menu->owner_action](menu->owner);
}

void resume_paged_menu_owner(CachedPagedMenu *menu) {
    resume_paged_owner[menu->owner_action](menu->owner);
}

ObjectNodeHeader *release_paged_menu_owner(CachedPagedMenu *menu) {
    return release_paged_owner[menu->owner_action](menu->owner);
}

s32 confirm_paged_owner_close(CachedPagedMenu *menu) {
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_item_equip(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_EQUIP;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_item_unequip(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_TAKE_OFF;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_item_use(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_USE;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_item_hold(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_HAVE;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_familiar_deployment(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_RETURN;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_familiar_alternate_deployment(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_FREE;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_item_heat_up(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_HEAT_UP;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_item_registration_mode_two(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_PICK_UP;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_item_registration_mode_one(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_PUT_IN;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Publish the item and player-action code before closing the menu. */
s32 request_familiar_target(CachedPagedMenu *menu) {
    DungeonMenuItemSelection *selection = &selected_item_record_alias;
    DungeonItemEntry *item = menu->item;
    selection->request = MENU_REQUEST_GIVE;
    selection->subject.item = item;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

s32 request_familiar_slot_change(CachedPagedMenu *menu) {
    s32 request = MENU_REQUEST_COLLAR_SECOND;

    selected_item_record_alias.subject.item = menu->item;
    if (menu->familiar_slot == MENU_ACTOR_R2_FAMILIAR) {
        request = MENU_REQUEST_COLLAR_FIRST;
    }
    selected_item_record_alias.request = request;
    close_paged_menu_owner(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Mark the first item and resume the owner so the player can choose a second item. */
/* Mark the first item and resume the owner so the player can choose a second item. */
s32 request_marked_item_use(CachedPagedMenu *menu) {
    DungeonItemEntry *item;
    DungeonMenuItemSelection *selection;

    menu->item->flags |= ITEM_MARKED;
    selection = &selected_item_record_alias;
    item = menu->item;
    selection->request = MENU_REQUEST_USE_ON_ITEM;
    selection->subject.item = item;
    dispatch_paged_owner_resume(menu);
    return PAGED_MENU_ACTION_DONE;
}

/* Release the current owner once and retry opening the follow-up menu if allocation fails. */
s32 open_paged_fusion_menu(CachedPagedMenu *menu) {
    if (menu->owner_released == 0) {
        menu->owner_released = 1;
        menu->owner = release_paged_menu_owner(menu);
    }
    return create_cached_fusion_menu(menu->owner, menu->list_position) != NULL;
}

/* Release the current owner once and retry opening the follow-up menu if allocation fails. */
s32 open_paged_party_menu(CachedPagedMenu *menu) {
    if (menu->owner_released == 0) {
        menu->owner_released = 1;
        menu->owner = release_paged_menu_owner(menu);
    }
    return open_party_menu(menu->owner, menu->actor_index) != NULL;
}

/* Release the current owner once and retry opening the follow-up menu if allocation fails. */
s32 open_paged_linked_actor_menu(CachedPagedMenu *menu) {
    if (menu->owner_released == 0) {
        menu->owner_released = 1;
        menu->owner = release_paged_menu_owner(menu);
    }
    return open_linked_actor_menu(menu->owner, menu->actor_index) != NULL;
}

/* Release the current owner once and retry opening the follow-up menu if allocation fails. */
s32 open_paged_familiar_prompt(CachedPagedMenu *menu) {
    if (menu->owner_released == 0) {
        menu->owner_released = 1;
        menu->owner = release_paged_menu_owner(menu);
    }
    return create_cached_familiar_prompt_flow(menu->owner, menu->list_position) != NULL;
}

/* The item list uses these callback indices in the same order as the display labels. */
CachedPagedMenuAction cached_paged_menu_actions[PAGED_ACTION_COUNT] = {
    confirm_paged_owner_close,
    request_item_use,
    request_item_hold,
    view_paged_item,
    request_familiar_slot_change,
    request_familiar_deployment,
    request_familiar_alternate_deployment,
    open_paged_fusion_menu,
    open_paged_party_menu,
    open_paged_linked_actor_menu,
    request_item_equip,
    request_item_unequip,
    request_item_heat_up,
    open_paged_familiar_prompt,
    request_item_registration_mode_two,
    request_item_registration_mode_one,
    request_marked_item_use,
    request_familiar_target,
    request_item_use,
};

/* Poll cancel, confirm and directional repeat before advancing the row motion. */
void poll_paged_menu_input(CachedPagedMenu *menu) {
    GameWork *input = &g_game_work;

    if (input->controller.held != 0) {
        if (input->controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            release_paged_menu(menu);
            resume_paged_menu_owner(menu);
        } else if (input->controller.pressed & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            if (!dispatch_paged_menu_action(menu)) {
                NODE_HEADER(menu)->update_callback = run_paged_menu_action;
            }
            release_paged_menu(menu);
        } else if (input->controller.held & (PAD_UP | PAD_DOWN)) {
            s32 direction = 0;

            if (input->controller.pressed & PAD_DOWN) {
                direction = 1;
                menu->repeat_ticks = 0;
                menu->motion.row_transition_duration = 3;
            } else if (input->controller.pressed & PAD_UP) {
                direction = -1;
                menu->repeat_ticks = 0;
                menu->motion.row_transition_duration = 3;
            } else if (menu->repeat_ticks >= 3) {
                menu->repeat_ticks--;
                if (input->controller.held & PAD_DOWN) {
                    direction = 1;
                    menu->motion.row_transition_duration = 2;
                } else if (input->controller.held & PAD_UP) {
                    direction = -1;
                    menu->motion.row_transition_duration = 2;
                }
            } else {
                menu->repeat_ticks++;
            }
            if (direction != 0) {
                SD_Call(AUDIO_CURSOR_MOVE);
                menu->motion.row_transition_progress = 0;
                menu->motion.previous_row = menu->motion.selected_row;
                menu->motion.selected_row = advance_index_with_single_wrap(menu->motion.selected_row,
                                                                           direction, menu->motion.entry_count);
            }
        }
    }
    update_cached_paged_row_motion(menu);
}

void run_paged_menu_input(CachedPagedMenu *menu) {
    poll_paged_menu_input(menu);
}

void update_paged_menu_opening(CachedPagedMenu *menu, struct ObjectPosition *position,
                               ItemMenuDisplayLinks *display) {
    display->display->x = menu->motion.initial_x + (menu->motion.distance_x * menu->motion.opening_ticks) / 4;
    display->display->y = menu->motion.initial_y + (menu->motion.distance_y * menu->motion.opening_ticks) / 4;
    display->display->depth =
        menu->motion.initial_depth + (menu->motion.distance_depth * menu->motion.opening_ticks) / 4;
    display->position->position.rotation_y = menu->motion.opening_ticks * 256 - ANGLE_QUARTER_TURN;
    if (++menu->motion.opening_ticks >= 5) {
        menu->motion.callback = run_paged_menu_input;
    }
    poll_paged_menu_input(menu);
}

void start_paged_menu_opening(CachedPagedMenu *menu, struct ObjectPosition *position,
                              ItemMenuDisplayLinks *display) {
    menu->motion.opening_ticks++;
    display->position->position.rotation_y = ANGLE_QUARTER_TURN - menu->motion.opening_ticks * 256;
    menu->motion.callback = update_paged_menu_opening;
}

void cancel_paged_menu(CachedPagedMenu *menu) {
    resume_paged_menu_owner(menu);
    release_paged_menu(menu);
}

void update_cached_paged_row_motion(CachedPagedMenu *menu) {
    s32 cursor_row;
    s32 delta_y;
    s32 index;

    cursor_row = menu->motion.previous_row;
    delta_y = ((menu->motion.selected_row - cursor_row) * (menu->motion.row_transition_progress << 4)) /
                  menu->motion.row_transition_duration +
              10;
    menu->parts[ITEM_ROW_CURSOR]->position->y = cursor_row * 16 + delta_y;
    for (index = 0; index < menu->motion.entry_count; index++) {
        s32 level = menu->row_highlight[index];
        ItemMenuPart *row_panel;
        s32 offset_x;

        menu->row_highlight[index] = index == menu->motion.selected_row
                                         ? brighten_cached_menu_highlight(level, menu->motion.row_transition_duration,
                                                                          menu->motion.row_transition_progress)
                                         : fade_cached_menu_highlight(level);
        row_panel = menu->parts[ITEM_ROW_PANEL + index];
        offset_x = menu->row_highlight[index];
        row_panel->position->x = offset_x + 52;
        menu->parts[ITEM_ROW_TEXT + index]->position->x = offset_x + 143;
        menu->parts[ITEM_ROW_LEFT + index]->position->x = offset_x + 9;
        menu->parts[ITEM_ROW_MIDDLE + index]->position->x = offset_x + 97;
        menu->parts[ITEM_ROW_PANEL + index]->position->color.c.r =
            menu->row_highlight[index] * 3 + MENU_ROW_IDLE_RED_GREEN;
        menu->parts[ITEM_ROW_PANEL + index]->position->color.c.g =
            menu->row_highlight[index] * 3 + MENU_ROW_IDLE_RED_GREEN;
        menu->parts[ITEM_ROW_PANEL + index]->position->color.c.b = menu->row_highlight[index] * 4 + MENU_ROW_IDLE_BLUE;
    }
    if (menu->motion.row_transition_progress < menu->motion.row_transition_duration) {
        menu->motion.row_transition_progress++;
    }
}

void init_paged_rows(CachedPagedMenu *menu) {
    s32 slot = ITEM_ROW_PANEL;

    if (slot < menu->motion.entry_count + ITEM_ROW_PANEL) {
        s32 panel_y = 10;

        do {
            menu->parts[slot]->position->y = panel_y;
            menu->parts[slot]->handler = menu->panel_packets;
            slot++;
            panel_y += 16;
        } while (slot < menu->motion.entry_count + ITEM_ROW_PANEL);
    }
    menu->parts[ITEM_ROW_CURSOR]->handler = menu_cursor_template;
    menu->parts[ITEM_ROW_COUNT_DISPLAY]->handler = get_menu_count_template(menu->motion.entry_count);
    menu->parts[ITEM_ROW_COUNT_DISPLAY]->position->y = menu->motion.entry_count * 8 + 2;
    slot = 0;
    if (slot < menu->motion.entry_count) {
        u8 *left_template = cached_selection_row_left_template;
        u8 *middle_template = cached_selection_row_middle_template;
        s32 marker_y = 10;

        do {
            menu->parts[ITEM_ROW_LEFT + slot]->position->y = marker_y;
            menu->parts[ITEM_ROW_LEFT + slot]->handler = left_template;
            menu->parts[ITEM_ROW_MIDDLE + slot]->position->y = marker_y;
            menu->parts[ITEM_ROW_MIDDLE + slot]->handler = middle_template;
            slot++;
            marker_y += 16;
        } while (slot < menu->motion.entry_count);
    }
    slot = ITEM_ROW_TEXT;
    if (slot < menu->motion.entry_count + ITEM_ROW_TEXT) {
        s32 action_y = 130;

        do {
            const char *text = get_paged_item_action_label(menu->entry_ids[slot - ITEM_ROW_TEXT]);
            void *label = create_label_glyph_entries(text, GLYPH_LABEL_STYLE);

            menu->parts[slot]->handler = label;
            menu->parts[slot]->position->y = action_y;
            slot++;
            action_y += 16;
        } while (slot < menu->motion.entry_count + ITEM_ROW_TEXT);
    }
    menu->motion.row_transition_duration = 1;
    menu->motion.row_transition_progress = 1;
    style_paged_rows(menu);
}

void init_paged_request(CachedPagedMenu *menu, s32 list_index, s32 selected_row,
                        ObjectNodeHeader *owner, DungeonItemEntry *item,
                        s32 owner_action, s32 source_mode) {
    menu->owner = owner;
    menu->motion.selected_row = selected_row;
    menu->list_position = list_index;
    menu->owner_action = owner_action;
    menu->source_mode = source_mode;
    menu->item = item;
    if (item->kind == ITEM_KIND_FAMILIAR) {
        menu->actor_index = get_menu_actor_index(get_familiar_item_actor(item));
    }
    build_item_action_options(menu);
    init_paged_panel_packets(menu->panel_packets);
    menu->motion.callback = start_paged_menu_opening;
    if (menu->motion.entry_count == 0) {
        SD_Call(AUDIO_REFUSED);
        NODE_HEADER(menu)->update_callback = cancel_paged_menu;
    }
}

void init_paged_menu(CachedPagedMenu *menu, s32 list_index, s32 selected_row,
                     ObjectNodeHeader *owner, s32 x, s32 y, struct DungeonItemEntry *item,
                     s32 owner_action, s32 source_mode) {
    init_paged_request(menu, list_index, selected_row, owner, item, owner_action, source_mode);
    init_item_menu_list_position(&menu->motion, &menu->links, &menu->display, &menu->display_position, x, y);
    init_paged_rows(menu);
}

s32 prepare_paged_parts(CachedPagedMenu *menu, s32 count) {
    s32 ready = 0;
    void **resources = menu->resources;

    menu->parts = rebuild_pointer_pool(resources, count, PAGED_RESOURCE_SLOTS);
    if (menu->parts != NULL) {
        menu->panel_packets = append_allocated_node_body(resources, PAGED_RESOURCE_SLOTS);
        if (menu->panel_packets != NULL) {
            menu->part_vectors.words.rotation_xy = display_vector_defaults.rotation_xy;
            menu->part_vectors.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
            menu->part_vectors.words.offset_yz = display_vector_defaults.offset_yz;
            set_menu_part_vectors(menu->parts, &menu->part_vectors, ITEM_ROW_PART_COUNT);
            ready = 1;
        }
    }
    return ready;
}

ObjectNodeHeader *open_paged_item_menu(ObjectNodeHeader *owner, s32 list_index,
                                       s32 selected_row, s32 x, s32 y,
                                       struct DungeonItemEntry *item) {
    return create_paged_menu_node(owner, list_index, selected_row, x, y, item, PAGED_OWNER_MENU_PAIR,
                                  PAGED_SOURCE_INVENTORY);
}

ObjectNodeHeader *open_paged_action_item_menu(ObjectNodeHeader *owner, s32 list_index,
                                              s32 selected_row, s32 x, s32 y,
                                              struct DungeonItemEntry *item, s32 source_mode) {
    return create_paged_menu_node(owner, list_index, selected_row, x, y, item, PAGED_OWNER_ACTION_NODE, source_mode);
}

ObjectNodeHeader *open_paged_item_menu_with_source(ObjectNodeHeader *owner, s32 list_index,
                                                   s32 selected_row, s32 x, s32 y,
                                                   struct DungeonItemEntry *item, s32 source_mode) {
    return create_paged_menu_node(owner, list_index, selected_row, x, y, item, PAGED_OWNER_MENU_PAIR, source_mode);
}

ObjectNodeHeader *create_familiar_assignment_menu(ObjectNodeHeader *owner, s32 list_index,
                                                  s32 selected_row, s32 x, s32 y,
                                                  struct DungeonItemEntry *item, s32 slot) {
    ObjectNodeHeader *node = create_paged_menu_node(owner, list_index, selected_row, x, y, item,
                                                    PAGED_OWNER_FAMILIAR_PROMPT, PAGED_SOURCE_INVENTORY);

    if (node != NULL) {
        CachedPagedMenu *menu = NODE_BODY(node);

        menu->familiar_slot = slot;
    }
    return node;
}

/* The reverse draw order ends when the chain builder sees the count as an index. */
u8 cached_paged_draw_order[28] = {
    ITEM_ROW_COUNT_DISPLAY, ITEM_ROW_CURSOR, ITEM_ROW_PANEL, 15, 16, 17, 18, 19, ITEM_ROW_LEFT, 3, 4, 5, 6, 7,
    ITEM_ROW_MIDDLE, 9, 10, 11, 12, 13, ITEM_ROW_TEXT, 21, 22, 23, 24, 25, ITEM_ROW_PART_COUNT, 0
};
RECT cached_paged_panel_rectangle = { -44, -8, 88, 16 };

ObjectNodeHeader *create_paged_menu_node(ObjectNodeHeader *owner, s32 list_index,
                                         s32 selected_row, s32 x, s32 y, DungeonItemEntry *item,
                                         s32 owner_action, s32 source_mode) {
    ObjectNodeHeader *node = alloc_list_node(0, &owner->next);

    if (node != NULL) {
        CachedPagedMenu *menu = NODE_BODY(node);

        if (prepare_paged_parts(menu, ITEM_ROW_PART_COUNT) != 0) {
            node->sprite = (SpriteFrameState *)&menu->links;
            menu->links.next = link_item_menu_display_entries(menu->parts);
            node->update_callback = invoke_body_update;
            init_paged_menu(menu, list_index, selected_row, owner, x, y, item, owner_action, source_mode);
            register_node(node, draw_tinted_node_sprites_scratch);
            return node;
        }
        release_null_terminated_entries(menu->resources);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

ObjectNodeHeader *open_paged_item_view(CachedPagedMenu *menu) {
    ObjectNodeHeader *owner = release_paged_menu_owner(menu);
    ObjectNodeHeader *view;

    if (menu->owner_action == PAGED_OWNER_MENU_PAIR) {
        DungeonItemEntry *item = menu->item;

        if (item->kind == ITEM_KIND_FAMILIAR) {
            return open_familiar_item_view(owner, menu->list_position, item);
        }
        return open_view_primary(owner, menu->list_position, item);
    }
    if (menu->owner_action == PAGED_OWNER_ACTION_NODE) {
        view = open_action_menu_item_view(owner, menu->list_position, menu->item);
    } else {
        view = open_familiar_assignment_item_view(owner, menu->list_position, menu->item);
    }
    return view;
}

s32 view_paged_item(CachedPagedMenu *menu) {
    if (menu->item->kind == ITEM_KIND_FAMILIAR) {
        get_familiar_item_actor(menu->item);
    }
    return (s32)open_paged_item_view(menu);
}

void init_paged_panel_packets(struct OutlinedGradientCommands *packets) {
    init_packet_pair_and_gradient(packets, &cached_paged_panel_rectangle);
}
