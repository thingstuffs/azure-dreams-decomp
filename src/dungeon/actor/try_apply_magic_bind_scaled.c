#include "common.h"
#include "dungeon/actor.h"


/* Test whether the target lookup with record-derived parameters is nonnegative. */
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"

u32 try_apply_magic_bind_scaled(ActorRecord *record, ActorRecord *target) {
    u8 scale;

    scale = record->level;
    return (u32) ~(s16)attempt_action_six_if_eligible(target, scale * 4, (scale >> 2) + 0x10) >> 0x1F;
}
