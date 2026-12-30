#include "shared/monster_ids.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"

/* The guide of the first visit is an ordinary Kewne again: in the hut, among the items and in what the player carries. */
void convert_first_visit_kewne_to_kewne(void) {
    s32 slot;
    u32 index;

    for (slot = TOWN_MONSTER_COUNT - 1; slot >= 0; slot--) {
        if (GAME_STATE->town_monster_entries[slot].kind == ITEM_KIND_FAMILIAR &&
            GAME_STATE->town_monster_entries[slot].subtype == MONSTER_KEWNE_FIRST_VISIT) {
            index = GAME_STATE->town_monster_entries[slot].flags & TOWN_MONSTER_RECORD_MASK;
            GAME_STATE->town_monster_entries[slot].subtype = MONSTER_KEWNE;
            GAME_STATE->town_monsters[index].species = MONSTER_KEWNE;
        }
    }
    for (slot = CARRIED_ITEM_COUNT - 1; slot >= 0; slot--) {
        if (GAME_STATE->items[slot].kind == ITEM_KIND_FAMILIAR &&
            GAME_STATE->items[slot].subtype == MONSTER_KEWNE_FIRST_VISIT) {
            GAME_STATE->items[slot].subtype = MONSTER_KEWNE;
        }
        if (GAME_STATE->carry.items[slot].kind == ITEM_KIND_FAMILIAR &&
            GAME_STATE->carry.items[slot].subtype == MONSTER_KEWNE_FIRST_VISIT) {
            index = GAME_STATE->carry.items[slot].flags & FAMILIAR_RECORD_MASK;
            GAME_STATE->carry.items[slot].subtype = MONSTER_KEWNE;
            GAME_STATE->carry.familiar_records[index].species = MONSTER_KEWNE;
        }
    }
}
