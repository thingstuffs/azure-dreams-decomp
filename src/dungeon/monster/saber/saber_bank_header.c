#include "dungeon/monster/saber.h"

const struct {
    struct ActorRecord *(*spawn)(s16, s16, s16, s16);
    void (*update)(ActorRecord *, ObjectPosition *, SpriteFrameState *);
} saber_bank_header = {
    spawn_saber,
    update_entity_callbacks_and_floor_motion,
};
