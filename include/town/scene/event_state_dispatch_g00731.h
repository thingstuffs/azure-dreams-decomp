/* Pool scene events: clears their flags and, when neither Bibian's nor Mia's pool event is pending, sets the next
 * one whose condition matches. */
#ifndef TOWN_SCENE_EVENT_STATE_DISPATCH_G00731_H
#define TOWN_SCENE_EVENT_STATE_DISPATCH_G00731_H

#include "common.h"
#include "script_symbols.h"
#include "shared/town_pointees.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

typedef struct TownEntry {
    s16 event_flag;
    s16 condition_flag;
    s16 require_set;
    s16 pad_06;
} TownEntry;

extern s32 func_80018964(s32);
extern void func_800188E4(s32 bit_index);
extern void func_8001886C(s32);

/* pool_event_dispatch_rules defines the cycle of the pool event cursor. */
enum PoolEventRuleCount {
    POOL_EVENT_RULE_COUNT = 7, /* Wrap the cursor and stop searching after one full pass through the rules */
};

extern TownEntry pool_event_dispatch_rules[POOL_EVENT_RULE_COUNT];

s32 are_pool_events_clear(void);
void clear_pool_event_flags(void);

#endif
