/* Use mode 1 with no enabled entries. In mode 2, replace an unlisted candidate with the first enabled entry. */
#ifndef TOWN_SCENE_PLAYER_HOME_EVENT_SELECTION_H
#define TOWN_SCENE_PLAYER_HOME_EVENT_SELECTION_H

#include "town/player/state.h"

#include "common.h"
#include "town/scene/entry_conditions.h"
#include "shared/town_event_state.h"
#include "script_symbols.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"

typedef s32 (*GetIndex)(s32);

typedef void (*UseValue)(s16, s32);

typedef void (*CallPair)(s32, s32);

#include "town/scene.h"
#include "town/scene/event.h"
#include "town/data.h"
s32 reset_event_selection_and_advance(void);
extern u8 home_default_script[];

s32 choose_valid_entry_or_fallback(s32 candidate);
void initialize_event_selection_state(s32 unused, s32 unused_second);
s32 start_event_or_init_selection(s32 fallback_first, s32 fallback_second);

#endif
