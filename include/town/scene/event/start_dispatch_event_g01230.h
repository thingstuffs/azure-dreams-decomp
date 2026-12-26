#ifndef TOWN_SCENE_EVENT_START_DISPATCH_EVENT_G01230_H
#define TOWN_SCENE_EVENT_START_DISPATCH_EVENT_G01230_H

#include "town/player/state.h"
/* Start dispatch event. Shared declarations. */

#include "common.h"
#include "shared/town_event_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "script_symbols.h"

extern void func_8001E578(s32 id);
extern void func_8001E5F0(s32 id);
#include "town/scene.h"

/* Shared import declarations; data casts preserve each measured view. */

/* Functions defined in this file. */
s32 start_dispatch_event(struct SceneObjectSet *unused_set);
s32 continue_town_event_dispatch(void);
s32 is_dispatch_state_two(void);
void select_next_event_state(void);

#endif
