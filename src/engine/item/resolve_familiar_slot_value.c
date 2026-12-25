#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"

#include "engine/item.h"
#include "slus.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/menu_cache.h"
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
