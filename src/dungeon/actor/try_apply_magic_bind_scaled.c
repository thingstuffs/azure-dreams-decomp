#include "common.h"
#include "dungeon/actor.h"


/* Try to bind the target's magic, with odds and duration from the source's level. Return 1 whether or not it works. */
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"

u32 try_apply_magic_bind_scaled(ActorRecord *source, ActorRecord *target) {
    u8 source_level;

    source_level = source->creature.level;
    return (u32) ~try_apply_magic_bind_status(target, source_level * 4, (source_level >> 2) + 0x10) >> 0x1F;
}
