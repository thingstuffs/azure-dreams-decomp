#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "dungeon/player/item.h"


/* Gives a thrown item's body the player's luck and the attack value of the item's kind. */
void set_thrown_item_attack_and_luck(ActorRecord *actor, DungeonItemEntry *item) {
    actor->creature.luck = primary_actor_record->creature.luck;
    actor->creature.current_attack = item_kind_damage_values[item->kind];
}
