#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "dungeon/player/item.h"


/* Gives a thrown item's body the player's luck and the attack value of the item's kind. */
void copy_item_category_damage(ActorRecord *actor, DungeonItemEntry *item) {
    actor->luck = primary_actor_record->luck;
    actor->current_attack = item_kind_damage_values[item->kind];
}
