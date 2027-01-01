/* Build the action list for an item according to its kind, where it is and whether a familiar is out. */
/* Build the action list for an item according to its kind, where it is and whether a familiar is out. */
#include "shared/dungeon_item_entries.h"
#include "slus.h"
#include "dungeon/menu_cache.h"
#include "dungeon/menu_cache_paged.h"
#include "engine/item.h"
#include "sdk/memory.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

s32 menu_has_familiar(void) {
    s32 active = 0;

    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED] != NULL ||
        primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE] != NULL) {
        active = 1;
    }
    return active;
}

/* The index into cached_paged_item_action_labels, the words of the menu, and into cached_paged_menu_actions. */
enum CachedItemOption {
    OPTION_USE = 1,
    OPTION_HAVE = 2,
    OPTION_NAME = 3,
    OPTION_COLLAR = 4,
    OPTION_RETURN = 5,
    OPTION_FREE = 6,
    OPTION_LINE_UP = 8,
    OPTION_COMMAND = 9,
    OPTION_EQUIPMENT = 10,
    OPTION_TAKE_OFF = 11,
    OPTION_HEAT_UP = 12,
    OPTION_SELECT = 13,
    OPTION_PICK_UP = 14,
    OPTION_PUT_IN = 15,
    OPTION_USE_ON_ITEM = 16,
    OPTION_GIVE = 17,
    OPTION_STEP = 18,
};

/* Populate the available actions for the current item and its source. */
void build_item_action_options(CachedPagedMenu *menu) {
    s32 index = 0;
    s32 format = itemCategoryTable[menu->item->kind].name_format;

    bzero(menu->entry_ids, sizeof(menu->entry_ids));
    if (format == ITEM_FORMAT_PLAIN) {
        if (menu->source_mode == PAGED_SOURCE_FLOOR) {
            menu->entry_ids[index++] = OPTION_PICK_UP;
        } else if (menu->source_mode == PAGED_SOURCE_HELD) {
            menu->entry_ids[index++] = OPTION_PUT_IN;
        }
        if (itemCategoryTable[menu->item->kind].records.full[menu->item->subtype].flags & ITEM_ASKS_SECOND_ITEM) {
            menu->entry_ids[index++] = OPTION_USE_ON_ITEM;
        } else {
            menu->entry_ids[index++] = OPTION_USE;
        }
        if (menu->source_mode != PAGED_SOURCE_HELD) {
            menu->entry_ids[index++] = OPTION_HAVE;
        }
        if (read_item_category_flag_ten(menu->item)) {
            menu->entry_ids[index++] = OPTION_NAME;
        }
        if (menu_has_familiar()) {
            menu->entry_ids[index++] = OPTION_GIVE;
        }
    } else if (format == ITEM_FORMAT_EQUIPMENT) {
        if (menu->source_mode == PAGED_SOURCE_FLOOR) {
            menu->entry_ids[index++] = OPTION_PICK_UP;
        } else if (menu->source_mode == PAGED_SOURCE_HELD) {
            menu->entry_ids[index++] = OPTION_PUT_IN;
        }
        menu->entry_ids[index++] = (menu->item->flags & ITEM_IN_USE) ? OPTION_TAKE_OFF : OPTION_EQUIPMENT;
        if (menu->source_mode != PAGED_SOURCE_HELD) {
            menu->entry_ids[index++] = OPTION_HAVE;
        }
        if (menu_has_familiar()) {
            menu->entry_ids[index++] = OPTION_GIVE;
        }
    } else if (format == ITEM_FORMAT_EGG) {
        if (menu->source_mode == PAGED_SOURCE_FLOOR) {
            menu->entry_ids[index++] = OPTION_PICK_UP;
        } else if (menu->source_mode == PAGED_SOURCE_HELD) {
            menu->entry_ids[index++] = OPTION_PUT_IN;
        }
        if (menu->source_mode == PAGED_SOURCE_INVENTORY) {
            menu->entry_ids[index++] = OPTION_HEAT_UP;
        }
        if (menu->source_mode != PAGED_SOURCE_HELD) {
            menu->entry_ids[index++] = OPTION_HAVE;
        }
        if (read_item_category_flag_ten(menu->item)) {
            menu->entry_ids[index++] = OPTION_NAME;
        }
        if (menu_has_familiar()) {
            menu->entry_ids[index++] = OPTION_GIVE;
        }
    } else if (format == ITEM_FORMAT_FAMILIAR) {
        if (menu->source_mode == PAGED_SOURCE_INVENTORY) {
            ActorRecord *actor = get_familiar_item_actor(menu->item);
            if (menu->owner_action == PAGED_OWNER_FAMILIAR_PROMPT) {
                menu->entry_ids[index++] = OPTION_COLLAR;
            } else {
                menu->entry_ids[index++] = OPTION_SELECT;
            }
            menu->entry_ids[index++] =
                actor->creature.town_monster_slot >= TOWN_MONSTER_FREE_THRESHOLD ? OPTION_FREE : OPTION_RETURN;
            if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
                menu->entry_ids[index++] = OPTION_LINE_UP;
                if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                    menu->entry_ids[index++] = OPTION_COMMAND;
                }
            }
            menu->entry_ids[index++] = OPTION_NAME;
        }
    } else if (format == ITEM_FORMAT_TRAP) {
        menu->entry_ids[0] = OPTION_STEP;
        index = 1;
    }
    menu->motion.entry_count = index;
}

const char *get_paged_item_action_label(s32 action) {
    return cached_paged_item_action_labels[action];
}
