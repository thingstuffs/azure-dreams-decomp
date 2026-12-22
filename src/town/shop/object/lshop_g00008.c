/* Lshop. */
#include "town/shop/object/lshop_g00008.h"
#include "town/shop/object.h"
#include "shared/item_ids.h"
#include "town/shop.h"

/* Clear a shop object and its linked state after asserting that the reference matches. */
void clear_shop_object_and_link(DungeonItemEntry *object_ref)
{
    TownResidentPage *global_page;
    TownResourceContext *context;
    GameState *state;
    TownSlotSnapshot *snapshots;
    s32 slot;

    global_page = (TownResidentPage *)0x80010000;
    context = global_page->scene_root;
    snapshots = context->town_state->item_monsters;
    state = context->town_state;
    slot = object_ref->flags & 0x1F;

    if (object_ref->subtype != snapshots[slot].species) {
        context->services->callback_168(lshop_assert_format, lshop_assert_filename, 0x41);
        global_page->scene_root->services->callback_174(1);
    }

    snapshots[slot].species = 0;
    slot = snapshots[slot].town_monster_slot & 0x3F;
    state->town_monster_entries[slot].subtype = 0;
    state->town_monster_entries[slot].kind = 0;
    state->town_monsters[slot].species = 0;
}

/* Clears a shop slot, releases the associated actor data for kind ITEM_KIND_FAMILIAR, and marks the slot unused with -1. */
void release_lshop_entry(s32 slotIndex) {
    GameState *objectTableBase;
    DungeonItemEntry **objectSlot;
    DungeonItemEntry *object;

    objectTableBase = town_scene_root->town_state;
    objectSlot = objectTableBase->item_list;
    objectSlot += slotIndex;
    object = *objectSlot;
    if (object->kind == ITEM_KIND_FAMILIAR) {
        clear_shop_object_and_link(object);
    }
    *(s32 *)*objectSlot = 0;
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
    for (; read_index < 0x14; read_index += 1) {
        entry = entries[read_index];
        if (entry == 0) {
            break;
        }
        if (entry != removed_entry) {
            if (read_index != write_index) {
                entries[write_index] = entry;
            }
            write_index += 1;
        }
    }
    entries[write_index] = 0;
}

/* Return the first unused item slot, asserting on duplicate entries or a full pool. */
DungeonItemEntry *find_unused_item_slot(DungeonItemEntry **slot_list)
{
    u8 used_slots[0x100];
    DungeonItemEntry **slot_cursor;
    void *slot_base;
    void *slot_addr;
    s32 free_slot;
    u8 *used_map;
    u8 *used_flag;
    TownResourceContext *initial_root;
    GameState *loaded_base;

    slot_cursor = slot_list;
    initial_root = town_scene_root;
    loaded_base = initial_root->town_state;
    slot_base = loaded_base->items;
    clear_bytes(used_slots, 0x14);
    if (*slot_cursor != 0) {
        u8 *message;

        used_map = used_slots;
        do {
            message = lshop_assert_filename;
            slot_addr = *slot_cursor;
            if (used_map[(u32)(slot_addr - slot_base) >> 2] != 0) {
                TownResourceContext *root;
                TownServiceTable *call_table;
                u8 *name;

                root = town_scene_root;
                call_table = root->services;
                name = lshop_assert_format;
                call_table->callback_168(name, message, 0x71);
                town_scene_root->services->callback_174(1);
            }
            slot_addr = *slot_cursor;
            used_flag = used_map + ((u32)(slot_addr - slot_base) >> 2);
            *used_flag = 1;
            slot_cursor++;
        } while (*slot_cursor != 0);
    }

    free_slot = 0;
    if (used_slots[0] != 0) {
        u8 *scan_base;

        scan_base = used_slots;
        do {
            free_slot++;
        } while (scan_base[free_slot] != 0);
    }

    if (free_slot >= 0x14) {
        TownResourceContext *root;
        TownServiceTable *call_table;

        root = town_scene_root;
        call_table = root->services;
        call_table->callback_168(lshop_assert_format, lshop_assert_filename, 0x76);
        town_scene_root->services->callback_174(1);
    }
    return slot_base + free_slot * 4;
}

/* Copies a four-byte entry, clears its flag bits, and appends it to the object list. */
void append_town_item(const DungeonItemEntry *item)
{
    DungeonItemEntry **slot;
    DungeonItemEntry *entry;

    slot = town_scene_root->town_state->item_list;
    entry = find_unused_item_slot(slot);
    if (entry == 0) {
        town_scene_root->services->callback_168(lshop_assert_format, lshop_assert_filename, 0x80);
        ((TownFatal1 *)town_scene_root->services->callback_174)(1);
    }
    *entry = *item;
    entry->flags &= 0x5F;
    while (*slot != 0)
        slot++;
    slot[0] = entry;
    slot[1] = 0;
}
