/* The restaurant's scene cell code selects a response handler or event processing. For code 3, the scene mode
 * selects Patty's response. */
#ifndef TOWN_SCENE_RESTAURANT_DISPATCH_BY_SCENE_CELL_CODE_H
#define TOWN_SCENE_RESTAURANT_DISPATCH_BY_SCENE_CELL_CODE_H

#include "common.h"
#include "town/scene/mode_data.h"

extern void func_80018570(void);
extern u8 *restaurant_marked_mode_response_pointers[];
extern u8 *select_mode_response_or_none(s32, s32, s32 person_id, s32);
extern void *process_event_ids_and_succeed(void);

u8 *select_mode_response_and_mark_entry(s32 unused_context, s32 unused_arg, s32 person_id);
u8 *dispatch_by_scene_cell_code(s32 handler_input_a, s32 handler_input_b, s32 person_id, s32 handler_input_d);

#endif
