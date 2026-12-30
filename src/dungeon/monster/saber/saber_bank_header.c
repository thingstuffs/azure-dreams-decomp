#include "dungeon/monster/saber.h"

const struct {
    struct ActorRecord *(*spawn)(s16, s16, s16, s16);
    void (*update)(ActorRecord *, ObjectPosition *, SpriteFrameState *);
} saber_bank_header = {
    spawn_saber,
    update_monster_motion_and_facing_second,
};
