#include "engine/entity.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor.h"

/* Apply and clear the pending HP change, keeping HP from 0 to max_hp. A damage guard cancels a loss. */
void apply_actor_hp_delta(ActorRecord *entity) {
    s32 hp;
    s32 max_hp;

    if ((entity->creature.hp_delta < 0) && (get_entity_effect_value(&entity->creature, STATUS_DAMAGE_GUARD) != 0)) {
        entity->creature.hp_delta = 0;
    }

    hp = entity->creature.hp;
    hp += entity->creature.hp_delta;
    if (hp < 0) {
        hp = 0;
    } else if (hp >= ACTOR_STAT_LIMIT) {
        hp = ACTOR_STAT_MAX;
    }
    entity->creature.hp = hp;
    max_hp = entity->creature.max_hp;
    entity->creature.hp_delta = 0;
    if ((u32)max_hp < entity->creature.hp) {
        entity->creature.hp = max_hp;
    }
}
