#ifndef DUNGEON_MONSTER_GHOSH_TRAIL_EMITTER_H
#define DUNGEON_MONSTER_GHOSH_TRAIL_EMITTER_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "dungeon/monster/ghosh.h"

/* Countdown body shared by the cascading emitter and the rising emitter it spawns.
 * Both creators allocate kind 0x212 and initialize the same two halfwords. */
typedef struct GhoshTrailEmitterBody {
    /* PAD: Bytes 0x00-0x15 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal, made by a direct call. */
    u8 pad_00[0x16];
    s16 remaining_ticks;
    s16 duration;
} GhoshTrailEmitterBody;

/* The overhead burst keeps a private sprite source after the countdown.
 * The rising and cascading emitters use the external frame table. */
typedef struct GhoshOverheadBurstBody {
    GhoshTrailEmitterBody countdown;
    u8 pad_1A[0xE];
    SpritePartTexture sprite_source;
} GhoshOverheadBurstBody;

extern SpritePartTexture ghosh_boss_overhead_sprite_source_template;

#endif
