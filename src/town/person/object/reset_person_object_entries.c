#include "common.h"
#include "engine/entity.h"
#include "town/person/object.h"

/* Clears object entries and flags, restores saved fields, and updates the object. */
void reset_person_object_entries(ActorRecord *object)
{
    s32 entry_index;

    for (entry_index = 3; entry_index >= 0; entry_index--) {
        object->status[entry_index].type = 0;
        object->status[entry_index].value = 0;
    }

    object->flags1C &= 0xFBFFE107;
    object->mp_fraction = 0xFF;
    object->hp = object->max_hp;
    object->mp = object->max_mp;
    object->current_attack = object->base_attack;
    object->current_defense = object->base_defense;
    apply_entity_effects(object);
}
