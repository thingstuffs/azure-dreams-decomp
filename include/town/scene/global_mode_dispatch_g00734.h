/* Run the operation selected by the global mode.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_805D29B4, CL:town/func_805D2A4C.
 * Exclude the weaker left town/func_805D29B4 join; complete file edges remain unknown.
 */
#ifndef TOWN_SCENE_GLOBAL_MODE_DISPATCH_G00734_H
#define TOWN_SCENE_GLOBAL_MODE_DISPATCH_G00734_H

#include "common.h"
#include "town/scene/mode_data.h"

extern void func_80018570(void);
extern s32 restaurant_marked_mode_response_pointers[];
extern s32 select_mode_response_or_none(s32, s32, s32, s32);
extern s32 process_event_ids_and_succeed(void);

/* Functions defined in this translation unit. */
s32 select_mode_response_and_mark_entry(s32 unused_context, s32 unused_arg, s32 event_kind);
s32 dispatch_by_global_mode(s32 handler_input_a, s32 handler_input_b, s32 handler_input_c, s32 handler_input_d);

#endif
