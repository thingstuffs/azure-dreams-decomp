#include "engine/entity.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor.h"

/* Apply and clear the value delta, clamping the result to the byte range and state limit. */
void apply_clamped_actor_value_delta(ActorRecord *entity) {
    s32 value;

    if ((entity->hp_delta < 0) && ((s16)get_entity_effect_value(entity, STATUS_DAMAGE_GUARD) != 0)) {
        entity->hp_delta = 0;
    }

    value = entity->hp;
    value += entity->hp_delta;
    if (value < 0) {
        value = 0;
    } else if (value >= 0x100) {
        value = 0xFF;
    }
    entity->hp = value;
    value = entity->max_hp;
    entity->hp_delta = 0;
    if ((u32)value < entity->hp) {
        entity->hp = value;
    }
}
