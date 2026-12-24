#include "shared/item_ids.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/player/item.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "slus.h"
#include "dungeon/actor/effect.h"


/* Snapshot records and state fields, converting stored pointers to table indices. */
void snapshot_inventory_and_familiars(void *input_state) {
    s32 record_index;
    DungeonItemEntry *entry;
    GameState *globals;
    GameState *state_base;
    u32 field_value;
    u32 saved_setting;
    PlayerRecord *state;
    s32 slot_index;
    ActorRecord *src_cursor;
    FamiliarRecord *stored;

    state = input_state;
    build_entity_slot_snapshot(&GAME_STATE->carry.player, input_state);

    entry = GAME_STATE->items;
    for (slot_index = 0x13; slot_index >= 0; slot_index--) {
        if (entry->kind == ITEM_KIND_FAMILIAR && (entry->flags & ITEM_IN_USE)) {
            record_index = entry->flags & FAMILIAR_RECORD_MASK;
            /* The slot points at the live actor, whose first part is the record, or at the saved record. */
            stored = familiar_record_slots[record_index];
            src_cursor = familiar_record_slots[record_index];
            if (get_entity_effect_value(src_cursor, STATUS_FROG) != 0) {
                src_cursor->species = src_cursor->tail.scratch.common.unk_A8;
            }
            familiar_record_storage[record_index] = *stored;
            familiar_record_slots[record_index] = &familiar_record_storage[record_index];
        }
        entry++;
    }

    globals = GAME_STATE;
    slot_index = 0x13;
    do {
        globals->carry.items[slot_index] = globals->items[slot_index];
        /* get_bounded_stride_index takes the addresses as integers. */
        globals->carry.item_list[slot_index] = get_bounded_stride_index((unsigned long)globals->item_list[slot_index], (unsigned long)GAME_STATE->items, 4, 0x14);
        globals->carry.familiar_records[slot_index] = familiar_record_storage[slot_index];
        globals->carry.familiar_slots[slot_index] = get_bounded_stride_index((unsigned long)familiar_record_slots[slot_index],
                                        (unsigned long)familiar_record_storage, 0x8C, 0x14);
        slot_index -= 1;
    } while (slot_index >= 0);

    slot_index = 1;
    do {
        /* get_bounded_stride_index takes the addresses as integers. */
        GAME_STATE->carry.familiar_items[slot_index] = get_bounded_stride_index((unsigned long)state->familiar_items[slot_index], (unsigned long)GAME_STATE->items, 4, 0x14);
        slot_index -= 1;
    } while (slot_index >= 0);

    state_base = GAME_STATE;
    field_value = state_base->egg_counter;
    saved_setting = state_base->fruit_counter;
    state_base->egg_counter_saved = field_value;
    state_base->fruit_counter_saved = saved_setting;
    field_value = state->luck_phase;
    state_base->carry.player_F8 = field_value;
    field_value = state->dungeon_money;
    state_base->carry.dungeon_money = field_value;
    field_value = state->familiar_slot_state[0];
    state_base->carry_player_FA[0] = field_value;
    field_value = state->familiar_slot_state[1];
    state_base->carry_player_FA[1] = field_value;
    snapshot_item_flag_bitmap(saved_setting);
}
