#include "common.h"
#include "dungeon/actor.h"


/* Test whether the target lookup with record-derived parameters is nonnegative. */
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"

u32 try_apply_magic_bind_scaled(ActorRecord *source, ActorRecord *target) {
    u8 scale;

    scale = source->creature.level;
    return (u32) ~try_apply_magic_bind_status(target, scale * 4, (scale >> 2) + 0x10) >> 0x1F;
}
