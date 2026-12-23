#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"

#include "engine/item.h"
#include "slus.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/menu_cache.h"
/* Resolves an indexed value and converts it unless its code is 2. */
ActorRecord *resolve_familiar_slot_value(int index)
{
    ActorRecord *value;
    s32 value_code;
    if (is_type_twenty(index)) {
        value = ((PlayerRecord *)primary_actor_record)->unk_124;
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
