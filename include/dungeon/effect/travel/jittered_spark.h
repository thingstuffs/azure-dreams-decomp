#ifndef DUNGEON_EFFECT_TRAVEL_JITTERED_SPARK_H
#define DUNGEON_EFFECT_TRAVEL_JITTERED_SPARK_H

#include "common.h"

/* Body allocated by create_spark_effect and advanced by update_spark_effect. */
typedef struct JitteredSparkEffectBody {
    /* PAD: Bytes 0x00-0x19, 0x1E-0x25 keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x1A];
    s16 heading;
    s16 remaining_steps;
    u8 pad_1E[0x8];
    s16 spawn_mode;
} JitteredSparkEffectBody;

#endif
