#include "engine/entity.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/actor.h"

/* Apply and clear the value delta, clamping the result to the byte range and state limit. */
void apply_clamped_actor_value_delta(void *entity) {
    ActorRecord *state = (ActorRecord *)entity;
    s32 value;

    if ((state->hp_delta < 0) && ((get_entity_effect_value(entity, STATUS_DAMAGE_GUARD) << 16) != 0)) {
        state->hp_delta = 0;
    }

    value = state->hp;
    value += state->hp_delta;
    if (value < 0) {
        value = 0;
    } else if (value >= 0x100) {
        value = 0xFF;
    }
    state->hp = (u8)value;
    value = state->max_hp;
    state->hp_delta = 0;
    if ((u32)value < state->hp) {
        state->hp = (u8)value;
    }
}
