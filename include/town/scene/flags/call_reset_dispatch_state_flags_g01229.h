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

extern void func_8001E5F0(s32 event_flag_id);

void *advance_event_state_after_reset(void);
void *advance_home_event_after_sekkyo(void);
void *get_home_response_or_reset_event(void);
void *get_callback_selected_table_value(void);
void run_event_opcode_script(void);
void reset_dispatch_state_and_flags(void);

#endif
