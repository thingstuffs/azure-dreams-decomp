#include "common.h"
#include "shared/entity.h"
#include "dungeon/player.h"

/* Add the pending HP gain to the actor's HP, limited to max_hp, and clear it. */
void apply_pending_byte_increase(void *unused_0, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    u8 updated_value;
    u8 value_limit;
    u8 pending;

    updated_value = actor->creature.hp;
    pending = actor->creature.hp_delta;
    updated_value += pending;
    value_limit = actor->creature.max_hp;
    actor->creature.hp = updated_value;
    if (value_limit < (u32) (updated_value & 0xFF)) {
        actor->creature.hp = value_limit;
    }
    actor->creature.hp_delta = 0;
}
