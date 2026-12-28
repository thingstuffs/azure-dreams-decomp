#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"

#include "engine/item.h"
#include "slus.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/menu_cache.h"

/* Test whether a familiar record index is 20, which stands for the familiar the player lifts. */
int is_lifted_familiar_index(int type)
{
    return type == 0x14;
}

/* Test whether a familiar item stands for the familiar the player lifts: its record index is 20, one past the last record. */
int is_lifted_familiar_item(DungeonItemEntry *item)
{
    return is_lifted_familiar_index(item->flags & FAMILIAR_RECORD_MASK);
}

/* Returns the familiar of a record index, the lifted one for index 20, as the actor of the menu when it has one there. */
ActorRecord *resolve_familiar_slot_value(int index)
{
    ActorRecord *value;
    s32 value_code;
    if (is_lifted_familiar_index(index)) {
        value = ((PlayerRecord *)primary_actor_record)->carried_or_pushed_object;
    }
    else {
        value = familiar_record_slots[index];
    }
    value_code = get_menu_actor_index(value);
    if (value_code != 2) {
        value = get_menu_actor(value_code);
    }
    return value;
}
