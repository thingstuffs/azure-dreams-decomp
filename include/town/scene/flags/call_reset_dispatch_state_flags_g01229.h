#ifndef TOWN_SCENE_FLAGS_CALL_RESET_DISPATCH_STATE_FLAGS_G01229_H
#define TOWN_SCENE_FLAGS_CALL_RESET_DISPATCH_STATE_FLAGS_G01229_H

#include "town/player/state.h"
/* Run home event phases until one returns the object sets to display. */

#include "common.h"
#include "shared/town_event_state.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/object.h"

typedef s32 Callback(s32);

/* A handler of one phase of the event: the object sets that the scene shows now, or 0 to go on to the next phase. */
typedef SceneObjectSet *(*EventOpcodeHandler)(void);


extern s32 func_8001E82C(void);

void process_history_entries_by_mode(void);


extern SceneObjectSet *home_event_active_sets;


SceneObjectSet *advance_event_state_after_reset(void);
SceneObjectSet *advance_home_event_after_sekkyo(void);
SceneObjectSet *get_home_object_sets_or_reset_event(void);
SceneObjectSet *get_home_rank_object_sets(void);
void run_event_opcode_script(void);
void reset_dispatch_state_and_flags(void);

#endif
