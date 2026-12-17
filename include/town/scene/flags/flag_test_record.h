#ifndef TOWN_SCENE_FLAGS_FLAG_TEST_RECORD_H
#define TOWN_SCENE_FLAGS_FLAG_TEST_RECORD_H

#include "common.h"

/* Record prefix read by the two guarded bitmap tests. */
typedef struct FlagTestRecord {
    u8 pad_00[0x18];
    s16 flag;
} FlagTestRecord;

#endif
