/* Ask whether to leave the floor from a marked tile, or show a notice when no item action is available. */
/* Ask whether to leave the floor from a marked tile, or show a notice when no item action is available. */
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_paged.h"
#include "dungeon/menu_cache_selection.h"
#include "dungeon/player/held_item_kind_data.h"
#include "engine/item.h"
#include "engine/node/allocation.h"
#include "engine/runtime.h"
#include "shared/item_ids.h"
#include "slus.h"

/* Show the notice for an item action with no matching target. */
void show_cached_action_unavailable(void) {
    show_message_and_wait_button(item_action_nothing_found_notice);
}

void poll_item_action_confirmation(CachedItemActionMenu *menu) {
    s32 result = poll_window_switch_flags();

    if (result != WINDOW_SWITCH_NONE) {
        if (result == WINDOW_SWITCH_FIRST) {
            close_item_action_menus(NODE_HEADER(menu));
            enqueue_script_message_command();
            selected_item_record_alias.subject.item = NULL;
            selected_item_record_alias.request = MENU_REQUEST_FLOOR_EXIT;
        } else {
            schedule_action_menu_close(NODE_HEADER(menu));
            enqueue_script_message_command();
        }
    } else {
        poll_cached_action_owner_cancel(menu);
    }
}

void init_item_action(CachedItemActionMenu *menu, ObjectNodeHeader *owner) {
    DungeonItemEntry *selected = get_selected_item_data();

    menu->owner = owner;
    if (held_item_record.kind != ITEM_KIND_NONE) {
        menu->held_item = &held_item_record;
    }
    if (selected->kind != ITEM_KIND_NONE) {
        menu->selected_item = selected;
    }
    if (menu->held_item != NULL) {
        menu->selected_slot = ITEM_ACTION_HELD;
    } else {
        menu->selected_slot = ITEM_ACTION_FLOOR;
    }
}

ObjectNodeHeader *create_item_action_dialog(ObjectNodeHeader *owner, s32 unused_item_index) {
    ObjectNodeHeader *node = alloc_list_node(0, &owner->next);

    if (node != NULL) {
        CachedItemActionMenu *menu = NODE_BODY(node);
        void (*callback)(CachedItemActionMenu *);

        clear_win_sw0_resident_bit();
        init_item_action(menu, owner);
        if (menu->selected_item != NULL && menu->selected_slot == ITEM_ACTION_FLOOR &&
            menu->selected_item->kind == ITEM_KIND_ELEVATOR) {
            set_message_mode(MESSAGE_MODE_EXIT_PROMPT);
            call_message_mode_handler();
            dispatch_two_choice_message_with_suffix(
                itemCategoryTable[ITEM_KIND_ELEVATOR].records.brief[menu->selected_item->subtype].description);
            callback = poll_item_action_confirmation;
        } else {
            set_message_mode(MESSAGE_MODE_MENU);
            call_message_mode_handler();
            show_cached_action_unavailable();
            callback = check_action_close_signal;
        }
        node->update_callback = callback;
    }
    return node;
}

/* The first answer requests a floor exit. Either answer removes this notice without closing a parent menu. */
/* The first answer requests a floor exit. Either answer removes this notice without closing a parent menu. */
void poll_item_action_notice(CachedItemActionMenu *menu) {
    s32 result = poll_window_switch_flags();

    if (result != WINDOW_SWITCH_NONE) {
        if (result == WINDOW_SWITCH_FIRST) {
            enqueue_script_message_command();
            selected_item_record_alias.subject.item = NULL;
            selected_item_record_alias.request = MENU_REQUEST_FLOOR_EXIT;
        } else {
            enqueue_script_message_command();
        }
        NODE_MARK_REMOVE(menu);
    } else {
        poll_action_notice_cancel(menu);
    }
}

ObjectNodeHeader *create_cached_elevator_notice(ObjectNodeHeader *unused_owner, s32 unused_argument) {
    DungeonItemEntry *item = get_selected_item_data();
    ObjectNodeHeader *node = alloc_flagged_object_node(0);

    if (node != NULL) {
        clear_win_sw0_resident_bit();
        set_message_mode(MESSAGE_MODE_EXIT_PROMPT);
        call_message_mode_handler();
        dispatch_two_choice_message_with_suffix(
            itemCategoryTable[ITEM_KIND_ELEVATOR].records.brief[item->subtype].description);
        node->update_callback = poll_item_action_notice;
    }
    return node;
}
