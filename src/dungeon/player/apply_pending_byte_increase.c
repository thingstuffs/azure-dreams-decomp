#include "common.h"
#include "shared/entity.h"
#include "dungeon/player.h"

/* Apply the pending increase, clamp to the limit, and clear the pending value. */
void apply_pending_byte_increase(void *unused_0, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    u8 updated_value;
    u8 value_limit;
    u8 pending;

    updated_value = actor->hp;
    pending = actor->hp_delta;
    updated_value += pending;
    value_limit = actor->max_hp;
    actor->hp = updated_value;
    if (value_limit < (u32) (updated_value & 0xFF)) {
        actor->hp = value_limit;
    }
    actor->hp_delta = 0;
}
