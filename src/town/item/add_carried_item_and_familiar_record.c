/* Adds an item to the inventory if there is room; for a familiar it also creates its monster record with the default
 * name and links the item to it. */
#include "engine/resource.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "town/shop/item.h"
#include "town/data.h"
#include "town.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"

/* Copies an item into a slot and creates a saved actor record for ITEM_KIND_FAMILIAR entries. */
static DungeonItemEntry *add_item_and_create_familiar_record(s32 slot_index, const DungeonItemEntry *source_entry) {
    s32 record_index;
    GameState *game;
    DungeonItemEntry *entry;

    entry = find_unused_default_pool_slot();
    entry->subtype = source_entry->subtype;
    entry->kind = source_entry->kind;
    entry->amount = source_entry->amount;
    entry->flags = source_entry->flags;
    if (entry->kind == ITEM_KIND_FAMILIAR) {
        TownSlotSnapshot *record_buffer;

        memset(&town_actor_scratch, 0, 0x54);
        init_monster_from_stats(&town_actor_scratch, entry->subtype);
        apply_actor_template_and_direction(&town_actor_scratch, entry->subtype, NULL);
        record_buffer = &town_slot_snapshot;
        build_entity_slot_snapshot(record_buffer, &town_actor_scratch);
        record_index = find_first_vacant_record(GAME_STATE->item_monsters, FAMILIAR_RECORD_COUNT);
        GAME_STATE->item_monsters[record_index] = *record_buffer;
        __builtin_memcpy(GAME_STATE->item_monsters[record_index].name, get_default_creature_name(entry->subtype),
                         CREATURE_DEFAULT_NAME_SIZE);
        entry->flags = (entry->flags & ~(FAMILIAR_RECORD_MASK | ITEM_IN_USE)) | record_index;
    }
    game = GAME_STATE;
    game->item_list[slot_index] = entry;
    game->item_list[slot_index + 1] = NULL;
    return entry;
}

/* Creates an item in a free slot, returning NULL when no slot is available. The id comes before the kind. */
DungeonItemEntry *set_item_w0(s8 item_id, s8 item_kind, s8 amount, s8 flags) {
    DungeonItemEntry item;
    s32 slot;
    DungeonItemEntry *result;

    slot = get_item_chk();
    if (slot == -1) {
        result = NULL;
    } else {
        item.subtype = item_id;
        item.kind = item_kind;
        item.amount = amount;
        item.flags = flags;
        result = add_item_and_create_familiar_record(slot, &item);
    }
    return result;
}
