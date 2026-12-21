#ifndef INCLUDE_TOWN_SCENE_SCRIPT_HOOKS_H
#define INCLUDE_TOWN_SCENE_SCRIPT_HOOKS_H

#include "common.h"

void noop_scene_script_call(void);
void noop_scene_script_call_b(void);

/* The native and service dispatchers pass four script words. */
s32 save_context_and_dispatch_entry_type(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 f_LandBuildingNo(s32 entry_index, s32 unused_1, s32 unused_2, s32 unused_3);
s32 sb01_over_push(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

/* Return words consumed by script variable v15. */
s32 is_scene_event_flag_set(void);
s32 invoke_status_handler_with_code_780(void);
s32 has_fur_love_flag(void);
s32 store_scene_price_total(void);
s32 compute_scene_cost_total(void);
s32 register_command_records(void);
s32 prepare_and_register_entry_buffer(void);
void *bind_scene_pointer(void);
void *mcard_func_set(void);
s32 scr_func_koya_tamago_pal_ld(void);

extern s32 D_80019B88;
extern u8 D_80017800[];
extern void *D_800178D0;

#endif
