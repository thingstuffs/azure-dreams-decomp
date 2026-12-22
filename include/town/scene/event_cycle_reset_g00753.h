/* Reset the event buffer and advance the eight step counter. */
#ifndef TOWN_SCENE_EVENT_CYCLE_RESET_G00753_H
#define TOWN_SCENE_EVENT_CYCLE_RESET_G00753_H

#include "common.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

extern u16 town_event_cycle_index;
extern s8 *event_cycle_active_object_sets;
extern void func_80018548(s32);
extern void func_800185C0(s32);
extern s32 func_80018640(s32);

/* Functions defined in this file. */
void reset_buffer_and_event_flags(void);

#endif
