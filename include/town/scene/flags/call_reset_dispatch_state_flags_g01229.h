#ifndef TOWN_SCENE_FLAGS_CALL_RESET_DISPATCH_STATE_FLAGS_G01229_H
#define TOWN_SCENE_FLAGS_CALL_RESET_DISPATCH_STATE_FLAGS_G01229_H

#include "town/player/state.h"
/* Call reset dispatch state flags. Shared declarations. */

#include "common.h"
#include "shared/town_event_state.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

typedef s32 Callback(s32);

typedef void *(*EventOpcodeHandler)(void);


extern s32 func_8001E82C(void);

void process_history_entries_by_mode(void);

void func_8001E578(s32);

extern void *home_event_opcode_results[0x10];

/* Shared import declarations; data casts preserve each measured view. */
extern void func_8001E5F0(s32 event_flag_id);

/* Functions defined in this file. */
void *advance_event_state_after_reset(void);
void *tick_shop_event_state(void);
void *query_event_state_or_reset(void);
void *get_callback_selected_table_value(void);
void run_event_opcode_script(s32 setup_arg0, s32 setup_arg1, s32 setup_arg2, s32 setup_arg3);
void reset_dispatch_state_and_flags(void);

#endif
