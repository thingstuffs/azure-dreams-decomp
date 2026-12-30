#include "dungeon/monster/weadog.h"
#include "dungeon/monster/saber.h"

const struct {
    struct ActorRecord *(*spawn)(s16, s16, s16, s16);
    void (*update)(ActorRecord *, ObjectPosition *, SpriteFrameState *);
} weadog_bank_header = {
    spawn_weadog,
    update_monster_motion_and_facing_second,
};
