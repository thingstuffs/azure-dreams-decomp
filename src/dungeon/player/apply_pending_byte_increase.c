#include "common.h"
#include "shared/entity.h"
#include "dungeon/player.h"

/* Add the pending HP gain to the actor's HP, limited to max_hp, and clear it. */
void apply_pending_byte_increase(void *unused_0, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                 ActorRecord *actor) {
    u8 hp;
    u8 max_hp;
    u8 hp_delta;

    hp = actor->creature.hp;
    hp_delta = actor->creature.hp_delta;
    hp += hp_delta;
    max_hp = actor->creature.max_hp;
    actor->creature.hp = hp;
    if (max_hp < (u32)(hp & 0xFF)) {
        actor->creature.hp = max_hp;
    }
    actor->creature.hp_delta = 0;
}
