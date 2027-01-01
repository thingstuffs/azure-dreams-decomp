/* Find a familiar by its record index, including the one the player is carrying, and use its menu actor when available. */
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"

#include "engine/item.h"
#include "slus.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/menu_cache.h"

/* Test whether a familiar record index is 20, which stands for the familiar the player lifts. */
int is_lifted_familiar_index(int familiar_index) {
    return familiar_index == FAMILIAR_RECORD_LIFTED;
}

/* Test whether a familiar item stands for the familiar the player lifts: its record index is 20, one past the last record. */
int is_lifted_familiar_item(DungeonItemEntry *item) {
    return is_lifted_familiar_index(item->flags & FAMILIAR_RECORD_MASK);
}

/* Returns the familiar of a record index, the lifted one for index 20, as the actor of the menu when it has one there. */
ActorRecord *resolve_familiar_slot_value(int index) {
    ActorRecord *actor;
    s32 menu_index;
    if (is_lifted_familiar_index(index)) {
        actor = ((PlayerRecord *)primary_actor_record)->carried_or_pushed_object;
    } else {
        actor = familiar_record_slots[index];
    }
    menu_index = get_menu_actor_index(actor);
    if (menu_index != MENU_ACTOR_NO_FAMILIAR_SLOT) {
        actor = get_menu_actor(menu_index);
    }
    return actor;
}
