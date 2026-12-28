/* Puts the event cycle back to its start (object sets, index and script flags) and steps its index modulo eight. */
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

void reset_event_cycle_and_roll_sbs35_flags(void);

#endif
