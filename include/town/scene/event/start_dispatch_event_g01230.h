#ifndef TOWN_SCENE_EVENT_START_DISPATCH_EVENT_G01230_H
#define TOWN_SCENE_EVENT_START_DISPATCH_EVENT_G01230_H
/* Start dispatch event. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_804688AC. */

#include "common.h"
#include "shared/town_event_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "script_symbols.h"

#define FIELD(expr, type, offset) (*(type)((u8 *)(expr) + (offset)))

typedef void (*TownCallback)(s16, s16);

typedef struct S_8001975C_0 {
    u8 pad_00[0x20];
    void * unk_20;
} S_8001975C_0;

extern s32 func_8001E670(s32 id);
extern void func_8001E578(s32 id);
extern void func_8001E5F0(s32 id);
#include "town/scene.h"

/* Shared import declarations; data casts preserve each measured view. */

/* Functions defined in this translation unit. */
s32 start_dispatch_event(void *init_arg);
s32 continue_town_event_dispatch(void);
s32 is_dispatch_state_two(void);
void select_next_event_state(void);

#endif
