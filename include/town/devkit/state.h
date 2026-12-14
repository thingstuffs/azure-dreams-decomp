#ifndef TOWN_DEVKIT_STATE_H
#define TOWN_DEVKIT_STATE_H
/* Prototypes of the functions defined in src/town/devkit/state/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "town/devkit.h"

/* The stage and input code also needs the three-slot extent for the external symbol. */
extern DevkitFlagState *devkit_state_slots[3];

/* run_devkit_page_1_failure_callback.c */
void run_devkit_page_1_failure_callback(void);

/* run_devkit_page_2_failed_test_callback.c */
void run_devkit_page_2_failed_test_callback(void);

/* shop_check_selected_entry_state.c */
s32 get_selected_flag_state(s32 unused_selection);

/* shop_set_entry_step_flag.c */
void set_entry_bit_flag(s32 row_index, s32 entry_index);

/* shop_update_availability_flag.c */
void update_combined_flag(void);

extern s32 D_807009B4;
extern u8 devkit_flag_test_location_format[];
extern u8 devkit_flag_test_source_filename[];
extern s32 D_807013A4[];
/* Address of the first step_flags word, four bytes into the first row. */
extern s32 devkit_shop_entry_step_flags[];

/* set_entry_bit_flag at 0x800036D8. */
void set_flag_entry_has_bit(s32, s32);

#endif
