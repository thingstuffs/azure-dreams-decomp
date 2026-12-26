#include "dungeon/monster/block.h"
#include "dungeon/monster/saber.h"

const struct {
    struct ActorRecord *(*spawn)(s16, s16, s16, s16);
    void (*update)(ActorRecord *, ObjectPosition *, SpriteFrameState *);
} block_bank_header = {
    spawn_block_slot_g,
    update_entity_callbacks_and_floor_motion,
};
