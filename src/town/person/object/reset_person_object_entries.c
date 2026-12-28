#include "common.h"
#include "engine/entity.h"
#include "town/person/object.h"
#include "shared/actor_status_flags.h"

/* Clears the actor's statuses, refills HP and MP, resets attack and defense to their base and reapplies its effects. */
void clear_actor_status_and_restore_stats(ActorRecord *actor)
{
    s32 entry_index;

    for (entry_index = 3; entry_index >= 0; entry_index--) {
        actor->creature.status[entry_index].type = 0;
        actor->creature.status[entry_index].timer = 0;
    }

    actor->creature.state_flags &= ~(ACTOR_OUT_OF_ACTION | ACTOR_STATUS_MASK | ACTOR_MP_EMPTY);
    actor->creature.mp_fraction = 0xFF;
    actor->creature.hp = actor->creature.max_hp;
    actor->creature.mp = actor->creature.max_mp;
    actor->creature.current_attack = actor->creature.base_attack;
    actor->creature.current_defense = actor->creature.base_defense;
    apply_entity_effects(&actor->creature);
}
