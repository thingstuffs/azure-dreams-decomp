/* Item entry copy and its file-private helper. */
#include "town/shop/item_slot_copy.h"
#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "town/shop/item.h"
#include "town/data.h"
typedef struct S_800422DC_Other S_800422DC_Other;
typedef struct S_800422DC_Self S_800422DC_Self;
typedef struct S_800423C0_Obj S_800423C0_Obj;
typedef struct S_800423C0_Src S_800423C0_Src;
void *get_mode_table_entry(); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
/* extern */
/* extern */
/* extern */


/* Copies an item into a slot and creates a saved actor record for type 0x13 entries. */
static void *copy_item_entry_to_slot(s32 slot_index, TownItemSlotCopyInput *source_entry) {
    u8 *copy_dst;
    TownSlotSnapshot *copy_src;
    s32 record_index;
    void *detail_dst;
    DungeonItemEntry *entry;
    TownSlotModeDetails *detail_src;
    TownItemSlotWork *slot;
    void *slot_base;

    entry = find_unused_default_pool_slot();
    entry->subtype = source_entry->unk_00;
    entry->kind = source_entry->unk_01;
    entry->amount = source_entry->unk_02;
    entry->flags = source_entry->unk_03;
    if (entry->kind == 0x13) {
        memset(&town_actor_scratch, 0, 0x54);
        init_monster_from_stats(&town_actor_scratch, entry->subtype);
        apply_actor_template_and_direction(&town_actor_scratch, entry->subtype, 0);
        {
            TownSlotSnapshot *record_buffer;
            record_buffer = &town_slot_snapshot;
            copy_src = record_buffer;
            build_entity_slot_snapshot(record_buffer, &town_actor_scratch);
        }
        record_index = find_first_vacant_record((void *)0x800102F0, 0x14);
        copy_dst = (record_index * 0x54) + (u8 *)0x800102F0;
        *(TownSlotSnapshot *)copy_dst = *copy_src;
        detail_dst = (record_index * 0x54) + (u8 *)0x80010324;
        detail_src = get_mode_table_entry(entry->subtype);
        *(TownSlotModeDetails *)detail_dst = *detail_src;
        entry->flags = (u8) ((entry->flags & 0xC0) | record_index);
    }
    slot_base = (void *)0x80010000;
    slot = (slot_index * 4) + slot_base;
    slot->unk_29C = entry;
    slot->unk_2A0 = 0;
    return entry;
}

/* Creates an item from four parameter bytes in a free slot, returning NULL when no slot is available. */
void *set_item_w0(s8 item_byte_0, s8 item_byte_1, s8 item_byte_2, s8 item_byte_3) {
    s8 item_bytes[4];
    s32 slot;
    void *result;
    s8 *item_bytes_ptr;

    slot = get_item_chk();
    item_bytes_ptr = item_bytes;
    if (slot == -1) {
        result = 0;
    } else {
        item_bytes[0] = item_byte_0;
        item_bytes[1] = item_byte_1;
        item_bytes[2] = item_byte_2;
        item_bytes[3] = item_byte_3;
        result = copy_item_entry_to_slot(slot, item_bytes_ptr);
    }
    return result;
}
