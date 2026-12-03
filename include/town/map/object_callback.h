#ifndef INCLUDE_TOWN_MAP_OBJECT_CALLBACK_H
#define INCLUDE_TOWN_MAP_OBJECT_CALLBACK_H

#include "common.h"
#include "town/map/body.h"

typedef struct CallbackEntry CallbackEntry;
typedef s32 (*Callback)(CallbackEntry *);

struct CallbackEntry {
    Callback callback;
    s16 x;
    s16 y;
    s16 inner_range_x;
    s16 inner_range_y;
    s16 outer_range_x;
    s16 outer_range_y;
    s16 effect_a;
    s16 effect_b;
    s16 check_id;
    u8 pad_16[2];
};

struct ObjectPosition;
extern CallbackEntry map_active_callbacks[];

s32 trigger_effect_when_in_range(CallbackEntry *entry);
s32 switch_callback_beyond_distance_limit(CallbackEntry *entry);

void run_map_object_callback(TownMapBody *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);


void run_callbacks_unless_suppressed(void *object, struct ObjectPosition *position);
/* Registered code-address alias for run_callbacks_unless_suppressed. */


#endif
