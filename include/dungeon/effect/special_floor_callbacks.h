#ifndef DUNGEON_EFFECT_SPECIAL_FLOOR_CALLBACKS_H
#define DUNGEON_EFFECT_SPECIAL_FLOOR_CALLBACKS_H

#include "common.h"

/* One special-floor callback and the four arguments it is run with; a null callback ends a list. */
typedef struct IndexedEffectCallbackEntry {
    void (*callback)(s16, s16, s16, s16);
    s16 stored_arg0;
    s16 stored_arg1;
    s16 stored_arg2;
    s16 stored_arg3;
} IndexedEffectCallbackEntry;

extern IndexedEffectCallbackEntry *special_floor_callback_lists[4];

#endif
