#ifndef TOWN_DEVKIT_STATE_H
#define TOWN_DEVKIT_STATE_H
/* Prototypes of the functions defined in src/town/devkit/state/. */

#include "common.h"
#include "town/devkit.h"

/* shop_set_entry_step_flag.c */
void set_entry_bit_flag(s32 row_index, s32 entry_index);

extern s32 D_807009B4;
extern u8 devkit_flag_test_location_format[];
extern u8 devkit_flag_test_source_filename[];
/* Address of the first step_flags word, four bytes into the first row. */
extern s32 devkit_shop_entry_step_flags[];

/* set_entry_bit_flag at 0x800036D8. */
void set_flag_entry_has_bit(s32, s32);

#endif
