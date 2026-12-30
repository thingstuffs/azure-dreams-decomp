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
void snapshot_inventory_and_familiars(PlayerRecord *player_record) {
    PlayerRecord *player = player_record; /* BYTES: the parameter itself would take another register */
    DungeonItemEntry *item;
    ActorRecord *familiar;
    FamiliarRecord *stored;
    s32 i;
    s32 record_index;
    u32 fruit_counter;

    build_entity_slot_snapshot(&GAME_STATE->carry.player, &player->actor);
    item = GAME_STATE->items;
    for (i = CARRIED_ITEM_COUNT - 1; i >= 0; i--, item++) {
        if (item->kind == ITEM_KIND_FAMILIAR && (item->flags & ITEM_IN_USE)) {
            record_index = item->flags & FAMILIAR_RECORD_MASK;
            /* The slot points at the live actor, whose first part is the record, or at the saved record. */
            stored = familiar_record_slots[record_index];
            familiar = familiar_record_slots[record_index];
            if (get_entity_effect_value(&familiar->creature, STATUS_FROG) != 0) {
                familiar->creature.species = familiar->tail.scratch.frog.saved_species;
            }
            familiar_record_storage[record_index] = *stored;
            familiar_record_slots[record_index] = &familiar_record_storage[record_index];
        }
    }
    for (i = CARRIED_ITEM_COUNT - 1; i >= 0; i--) {
        GAME_STATE->carry.items[i] = GAME_STATE->items[i];
        GAME_STATE->carry.item_list[i] = get_bounded_stride_index((unsigned long)GAME_STATE->item_list[i],
                                                                  (unsigned long)GAME_STATE->items, sizeof(DungeonItemEntry), CARRIED_ITEM_COUNT);
        GAME_STATE->carry.familiar_records[i] = familiar_record_storage[i];
        GAME_STATE->carry.familiar_slots[i] = get_bounded_stride_index((unsigned long)familiar_record_slots[i],
                                                                      (unsigned long)familiar_record_storage, sizeof(FamiliarRecord), FAMILIAR_RECORD_COUNT);
    }
    for (i = 1; i >= 0; i--) {
        GAME_STATE->carry.familiar_items[i] = get_bounded_stride_index((unsigned long)player->familiar_items[i],
                                                                      (unsigned long)GAME_STATE->items, sizeof(DungeonItemEntry), CARRIED_ITEM_COUNT);
    }
    fruit_counter = GAME_STATE->fruit_counter;
    GAME_STATE->egg_counter_saved = GAME_STATE->egg_counter;
    GAME_STATE->fruit_counter_saved = fruit_counter;
    GAME_STATE->carry.luck_phase = player->luck_phase;
    GAME_STATE->carry.dungeon_money = player->dungeon_money;
    GAME_STATE->familiar_slot_state[COLLAR_SLOT_RED] = player->familiar_slot_state[COLLAR_SLOT_RED];
    GAME_STATE->familiar_slot_state[COLLAR_SLOT_BLUE] = player->familiar_slot_state[COLLAR_SLOT_BLUE];
    snapshot_item_flag_bitmap(fruit_counter);
}
