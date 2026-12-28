#include "engine/entity.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor.h"

/* Apply and clear the value delta, clamping the result to the byte range and state limit. */
void apply_actor_hp_delta(ActorRecord *entity) {
    s32 value;

    if ((entity->creature.hp_delta < 0) && (get_entity_effect_value(&entity->creature, STATUS_DAMAGE_GUARD) != 0)) {
        entity->creature.hp_delta = 0;
    }

    value = entity->creature.hp;
    value += entity->creature.hp_delta;
    if (value < 0) {
        value = 0;
    } else if (value >= 0x100) {
        value = 0xFF;
    }
    entity->creature.hp = value;
    value = entity->creature.max_hp;
    entity->creature.hp_delta = 0;
    if ((u32)value < entity->creature.hp) {
        entity->creature.hp = value;
    }
}
