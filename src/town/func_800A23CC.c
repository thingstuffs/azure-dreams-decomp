#include "town/shop/item_slot_copy.h"
#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "town.h"
#include "town/data.h"
#include "shared/game_state.h"

typedef struct S_800422DC_Other S_800422DC_Other;
typedef struct S_800422DC_Self S_800422DC_Self;
typedef struct S_800423C0_Obj S_800423C0_Obj;
typedef struct S_800423C0_Src S_800423C0_Src;

void *get_mode_table_entry(s32 mode); /* The result is used as a pointer; the definition returns an integer. */        /* extern */





/* Copies an entry into a slot, creating an associated record for type 0x13. */
void *copy_item_entry_to_slot(s32 slot_index, TownItemSlotCopyInput *source_entry) {
    TownSlotSnapshot *copy_src;
    s32 record_index;
    GameState *state;
    void *detail_dst;
    DungeonItemEntry *entry;
    void *detail_src;

    entry = find_unused_default_pool_slot();
    entry->subtype = source_entry->unk_00;
    entry->kind = source_entry->unk_01;
    entry->amount = source_entry->unk_02;
    entry->flags = source_entry->unk_03;
    if (entry->kind == 0x13) {
        memset(&town_actor_scratch, 0, 0x54);
        func_80042640(&town_actor_scratch, entry->subtype);
        apply_actor_template_and_direction(&town_actor_scratch, entry->subtype, 0);
        {
            TownSlotSnapshot *record_buffer;
            record_buffer = &town_slot_snapshot;
            copy_src = record_buffer;
            build_entity_slot_snapshot(record_buffer, &town_actor_scratch);
        }
        record_index = find_first_vacant_record(GAME_STATE->item_monsters, 0x14);
        GAME_STATE->item_monsters[record_index] = *copy_src;
        detail_dst = (record_index * 0x54) + (u8 *)0x80010324;
        detail_src = get_mode_table_entry(entry->subtype);
        *(TownSlotModeDetails *)detail_dst = *(TownSlotModeDetails *)detail_src;
        entry->flags = (u8) ((entry->flags & 0xC0) | record_index);
    }
    state = GAME_STATE;
    state->item_list[slot_index] = entry;
    state->item_list[slot_index + 1] = 0;
    return entry;
}
