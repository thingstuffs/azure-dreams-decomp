/* Add and remove carried items, clear the records of released familiars and close gaps in the inventory list. */
#include "shared/dungeon_item_entries.h"
#include "town/scene/common/carried_item_list.h"
#include "town/shop/object.h"
#include "shared/item_ids.h"
#include "town/shop.h"

/* Erases the familiar held by the item: its snapshot species, town monster entry and monster species, after checking
 * the species match. */
void clear_carried_familiar_and_town_monster(DungeonItemEntry *object_ref) {
    TownResourceContext *context;
    GameState *game;
    TownSlotSnapshot *snapshots;
    s32 slot;

    context = town_scene_root;
    snapshots = context->town_state->item_monsters;
    game = context->town_state;
    slot = object_ref->flags & FAMILIAR_RECORD_MASK;

    if (object_ref->subtype != snapshots[slot].species) {
        context->services->assert_printf(lshop_assert_format, lshop_assert_filename, 0x41);
        town_scene_root->services->assert_exit(1);
    }

    snapshots[slot].species = TOWN_SLOT_EMPTY_SPECIES;
    slot = snapshots[slot].town_monster_slot & TOWN_MONSTER_RECORD_MASK;
    game->town_monster_entries[slot].subtype = 0;
    game->town_monster_entries[slot].kind = ITEM_KIND_NONE;
    game->town_monsters[slot].species = TOWN_SLOT_EMPTY_SPECIES;
}

/* Zeroes the carried item at this list position, erasing a familiar it holds, and marks the position with -1. */
void release_lshop_entry(s32 slotIndex) {
    GameState *game;
    DungeonItemEntry **objectSlot;
    DungeonItemEntry *object;

    game = town_scene_root->town_state;
    objectSlot = game->item_list;
    objectSlot += slotIndex;
    object = *objectSlot;
    if (object->kind == ITEM_KIND_FAMILIAR) {
        clear_carried_familiar_and_town_monster(object);
    }
    CLEAR_ITEM_ENTRY(*objectSlot);
    *objectSlot = SHOP_ITEM_SLOT_EMPTY;
}

/* Compacts the zero-terminated entry list by removing entries equal to -1. */
void compact_lshop_entry_list(void) {
    DungeonItemEntry **entries;
    DungeonItemEntry *entry;
    s32 read_index;
    s32 write_index;
    DungeonItemEntry *removed_entry;

    write_index = 0;
    entries = town_scene_root->town_state->item_list;
    read_index = write_index;
    removed_entry = SHOP_ITEM_SLOT_EMPTY;
    for (; read_index < CARRIED_ITEM_COUNT; read_index += 1) {
        entry = entries[read_index];
        if (entry == NULL) {
            break;
        }
        if (entry != removed_entry) {
            if (read_index != write_index) {
                entries[write_index] = entry;
            }
            write_index += 1;
        }
    }
    entries[write_index] = NULL;
}

/* Return the first unused item slot, asserting on duplicate entries or a full pool. */
DungeonItemEntry *find_unused_item_slot(DungeonItemEntry **slot_list) {
    u8 used_slots[0x100];
    DungeonItemEntry *items = town_scene_root->town_state->items;
    s32 slot;

    clear_bytes(used_slots, CARRIED_ITEM_COUNT);
    while (*slot_list != NULL) {
        if (used_slots[((u8 *)*slot_list - (u8 *)items) / sizeof(*items)] != 0) {
            town_scene_root->services->assert_printf(lshop_assert_format, lshop_assert_filename, 0x71);
            town_scene_root->services->assert_exit(1);
        }
        used_slots[((u8 *)*slot_list - (u8 *)items) / sizeof(*items)] = 1;
        slot_list++;
    }

    for (slot = 0; used_slots[slot] != 0; slot++) {
    }

    if (slot >= CARRIED_ITEM_COUNT) {
        town_scene_root->services->assert_printf(lshop_assert_format, lshop_assert_filename, 0x76);
        town_scene_root->services->assert_exit(1);
    }
    return items + slot;
}

/* Copies an item into a free slot, clears its selected and unavailable flags, and appends it to the item list. */
void append_town_item(const DungeonItemEntry *item) {
    DungeonItemEntry **slot;
    DungeonItemEntry *entry;

    slot = town_scene_root->town_state->item_list;
    entry = find_unused_item_slot(slot);
    if (entry == NULL) {
        town_scene_root->services->assert_printf(lshop_assert_format, lshop_assert_filename, 0x80);
        town_scene_root->services->assert_exit(1);
    }
    *entry = *item;
    entry->flags &= ~(SHOP_ENTRY_UNAVAILABLE | SHOP_ENTRY_SELECTED);
    while (*slot != NULL) {
        slot++;
    }
    slot[0] = entry;
    slot[1] = NULL;
}
