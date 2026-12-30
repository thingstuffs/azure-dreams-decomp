#ifndef TOWN_SCENE_PLAYER_HOME_EVENT_SELECTION_AND_DISPATCH_H
#define TOWN_SCENE_PLAYER_HOME_EVENT_SELECTION_AND_DISPATCH_H

#include "town/player/state.h"
/* Start dispatch event. Shared declarations. */

#include "common.h"
#include "shared/town_event_state.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "script_symbols.h"

#include "town/scene.h"

s32 start_dispatch_event(struct SceneObjectSet *unused_set);
s32 continue_town_event_dispatch(void);
s32 is_dispatch_state_two(void);
void select_next_event_state(void);

#endif
