/* Switch between the inventory and a separate panel for the item on the floor and the one in hand. */
/* Switch between the inventory and a separate panel for the item on the floor and the one in hand. */
#include "dungeon/actor/ability_eligibility.h"
#include "engine/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_selection.h"
#include "dungeon/player/held_item_kind_data.h"
#include "engine/node/allocation.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"
#include "slus.h"

typedef ObjectNodeHeader *(*CachedMenuPanelRelease)(ObjectNodeHeader *node);
static const CachedMenuPanelRelease release_panel[2] = {
    release_item_display,
    release_storage_display,
};

typedef void (*CachedMenuPanelResume)(ObjectNodeHeader *node);
static const CachedMenuPanelResume resume_panel[2] = {
    resume_item_display,
    resume_storage_display,
};

/* Release the active item or storage panel through its matching callback. */
void release_menu_pair_active_panel(ObjectNodeHeader *node) {
    CachedItemList *menu = NODE_BODY(node);
    ObjectNodeHeader *panel = menu->panels[menu->active_panel];

    if (panel != NULL) {
        menu->panels[menu->active_panel] = release_panel[menu->active_panel](panel);
    }
}

/* Release the active panel before queuing the close message. */
void release_menu_pair_and_queue_message(CachedItemList *body) {
    release_menu_pair_active_panel(NODE_HEADER(body));
    enqueue_script_message_command();
}

ObjectNodeHeader *release_menu_pair_node(ObjectNodeHeader *node) {
    CachedItemList *list = NODE_BODY(node);

    release_menu_pair_and_queue_message(list);
    return remove_menu_and_get_owner(node, &list->owner);
}

void start_menu_pair_close(CachedItemList *list) {
    release_menu_pair_and_queue_message(list);
    if (ensure_menu_pair_close(list) == NULL) {
        NODE_HEADER(list)->update_callback = (void (*)())ensure_menu_pair_close;
    }
}

void finish_menu_pair_cleanup(ObjectNodeHeader *node) {
    CachedItemList *list = NODE_BODY(node);

    release_menu_pair_node(node);
    remove_selection_menu_and_owner(list->owner);
}

/* Release the storage panel's resources and parts, mark its node for removal and return 0 for the caller to store. */
ObjectNodeHeader *release_storage_display(ObjectNodeHeader *node) {
    CachedStoragePanel *panel = NODE_BODY(node);

    if (node != NULL) {
        release_null_terminated_entries(panel->resources);
        release_storage_components(panel);
        node->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

/* Refresh the active panel through its item or storage handler. */
void resume_menu_pair_panel(ObjectNodeHeader *node) {
    CachedItemList *list = NODE_BODY(node);
    s32 index = list->active_panel;
    ObjectNodeHeader *panel = list->panels[index];

    if (panel != NULL) {
        resume_panel[index](panel);
    }
}

void resume_menu_pair_for_second_item(ObjectNodeHeader *node) {
    CachedItemList *list = NODE_BODY(node);

    list->selecting_second_item = 1;
    resume_menu_pair_panel(node);
    submit_script_with_registered_context(cached_use_on_item_prompt);
}

s32 is_familiar_item(const DungeonItemEntry *item) {
    return item->kind == ITEM_KIND_FAMILIAR;
}

void refresh_storage_panel(CachedStoragePanel *panel) {
    refresh_storage_cursor(panel);
    populate_storage_panel_rows(panel);
}

void resume_storage_display(ObjectNodeHeader *node) {
    CachedStoragePanel *panel = NODE_BODY(node);

    panel->enabled = 1;
    refresh_storage_panel(panel);
    populate_storage_panel_rows(panel);
}

/* Select the item or storage panel from the current inventory index. */
s32 create_cached_pair_panel(CachedItemList *list) {
    s32 ready = 1;
    s32 extra_count;
    ObjectNodeHeader *window;

    extra_count = list->floor_entry != NULL;
    if (list->held_item != NULL) {
        extra_count++;
    }
    if ((list->position < list->count - extra_count) || list->count == 0) {
        list->active_panel = 0;
        window = create_item_display(NODE_HEADER(list));
        list->panels[0] = window;
    } else {
        list->active_panel = ready;
        window = create_held_and_floor_item_panel(NODE_HEADER(list));
        list->panels[1] = window;
    }
    if (window == NULL) {
        ready = 0;
    }
    return ready;
}

/* Reopen the panel for this index, skipping the opening animation for the item display. */
s32 reopen_cached_pair_panel(CachedItemList *list) {
    s32 ready = 1;
    s32 extra_count;
    ObjectNodeHeader *window;

    extra_count = list->floor_entry != NULL;
    if (list->held_item != NULL) {
        extra_count++;
    }
    if ((list->position + extra_count < list->count) || list->count == 0) {
        list->active_panel = 0;
        window = create_open_item_display(NODE_HEADER(list));
        list->panels[0] = window;
    } else {
        list->active_panel = ready;
        window = create_held_and_floor_item_panel(NODE_HEADER(list));
        list->panels[1] = window;
    }
    if (window == NULL) {
        ready = 0;
    }
    return ready;
}

/* Select the initial page and include the two optional item entries. */
void init_menu_pair(CachedItemList *list, s32 position,
                    ObjectNodeHeader *owner, s32 mode) {
    DungeonItemEntry *selected;
    s32 initial_position;
    s32 count;
    s32 page;

    selected = get_selected_item_data();
    list->owner = owner;
    list->entries = GAME_STATE->item_list;
    list->count = count_pointer_list_entries(GAME_STATE->item_list);
    list->position = position;
    list->mode = mode;
    if (list->count != 0) {
        list->last_page = (list->count - 1) / ITEM_MENU_PAGE_SIZE;
    }
    initial_position = list->position;
    count = list->count;
    if (initial_position < count) {
        page = initial_position / ITEM_MENU_PAGE_SIZE;
    } else {
        page = (count - 1) / ITEM_MENU_PAGE_SIZE;
    }
    list->page = page;
    if (held_item_record.kind != ITEM_KIND_NONE) {
        list->held_item = &held_item_record;
    }
    if (selected->kind != ITEM_KIND_NONE && selected->kind != ITEM_KIND_ELEVATOR) {
        list->floor_entry = selected;
    }
    /* BUG: With both extra entries empty, retail reads the kind through the
     * null second pointer. Address 1 holds zero on the console. */
    if (list->floor_entry != NULL || list->held_item->kind != ITEM_KIND_NONE) {
        list->last_page++;
        if (list->floor_entry != NULL) {
            list->count++;
            list->excluded_count++;
        }
        if (list->held_item != NULL) {
            list->count++;
            list->excluded_count++;
        }
    }
}

/* Create the menu pair node. If its panel cannot be made, queue a message, mark the node for removal and return 0. */
ObjectNodeHeader *create_menu_pair(ObjectNodeHeader *owner, s32 position, s32 mode) {
    ObjectNodeHeader *node = alloc_list_node(0, &owner->next);

    if (node != NULL) {
        CachedItemList *list = NODE_BODY(node);

        set_message_mode(MESSAGE_MODE_MENU);
        call_message_mode_handler();
        init_menu_pair(list, position, owner, mode);
        if (create_cached_pair_panel(list) != 0) {
            return node;
        }
        release_menu_pair_and_queue_message(list);
        NODE_HEADER(list)->flags |= NODE_REMOVE;
        node = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}

s32 reopen_menu_pair(ObjectNodeHeader *node) {
    CachedItemList *list = NODE_BODY(node);

    return reopen_cached_pair_panel(list);
}

ObjectNodeHeader *open_cached_inventory_or_dialog(ObjectNodeHeader *owner, s32 index) {
    s32 dialog_index = index;
    DungeonItemEntry *selected = get_selected_item_data();

    if (held_item_record.kind == ITEM_KIND_NONE) {
        if (selected->kind == ITEM_KIND_NONE || selected->kind == ITEM_KIND_ELEVATOR) {
            return create_item_action_dialog(owner, dialog_index);
        }
    }
    return create_menu_pair(owner, count_pointer_list_entries(GAME_STATE->item_list), 1);
}

void schedule_menu_pair_close(ObjectNodeHeader *node) {
    node->update_callback = start_menu_pair_close;
}
