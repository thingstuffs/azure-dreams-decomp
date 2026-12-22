#include "common.h"
#include "engine/entity.h"
#include "town/person/object.h"
#include "shared/actor_status_flags.h"

/* Clears object entries and flags, restores saved fields, and updates the object. */
void reset_person_object_entries(ActorRecord *actor)
{
    s32 entry_index;

    for (entry_index = 3; entry_index >= 0; entry_index--) {
        actor->status[entry_index].type = 0;
        actor->status[entry_index].value = 0;
    }

    actor->flags1C &= ~(ACTOR_OUT_OF_ACTION | ACTOR_STATUS_MASK | ACTOR_MP_EMPTY);
    actor->mp_fraction = 0xFF;
    actor->hp = actor->max_hp;
    actor->mp = actor->max_mp;
    actor->current_attack = actor->base_attack;
    actor->current_defense = actor->base_defense;
    apply_entity_effects(actor);
}
