/* Item entry copy and its file-private helper. */
#include "engine/resource.h"
#include "common.h"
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
typedef struct S_800423C0_Obj S_800423C0_Obj;
typedef struct S_800423C0_Src S_800423C0_Src;





/* Copies an item into a slot and creates a saved actor record for ITEM_KIND_FAMILIAR entries. */
static void *copy_item_entry_to_slot(s32 slot_index, const DungeonItemEntry *source_entry) {
    s32 record_index;
    GameState *state;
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
        apply_actor_template_and_direction(&town_actor_scratch, entry->subtype, 0);
        record_buffer = &town_slot_snapshot;
        build_entity_slot_snapshot(record_buffer, &town_actor_scratch);
        record_index = find_first_vacant_record(GAME_STATE->item_monsters, 0x14);
        GAME_STATE->item_monsters[record_index] = *record_buffer;
        __builtin_memcpy(GAME_STATE->item_monsters[record_index].name, get_mode_table_entry(entry->subtype),
                         CREATURE_DEFAULT_NAME_SIZE);
        entry->flags = (entry->flags & 0xC0) | record_index;
    }
    state = GAME_STATE;
    state->item_list[slot_index] = entry;
    state->item_list[slot_index + 1] = 0;
    return entry;
}

/* Creates an item from four parameter bytes in a free slot, returning NULL when no slot is available. */
void *set_item_w0(s8 item_byte_0, s8 item_byte_1, s8 item_byte_2, s8 item_byte_3) {
    DungeonItemEntry item;
    s32 slot;
    void *result;

    slot = get_item_chk();
    if (slot == -1) {
        result = 0;
    } else {
        item.subtype = item_byte_0;
        item.kind = item_byte_1;
        item.amount = item_byte_2;
        item.flags = item_byte_3;
        result = copy_item_entry_to_slot(slot, &item);
    }
    return result;
}
