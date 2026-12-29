#ifndef TOWN_DEVKIT_STATE_H
#define TOWN_DEVKIT_STATE_H
/* Set flag 0x1F9 when bit 0 of the selected shop entry's step word is set. */

#include "common.h"
#include "town/devkit.h"

/* shop_set_entry_step_flag.c */
void set_entry_bit_flag(s32 row_index, s32 entry_index);

extern s32 devkit_flag_test_setup_argument; /* passed on with the result; the routine that takes it does not read it */
extern u8 devkit_flag_test_location_format[];
extern u8 devkit_flag_test_source_filename[];
/* The second words of the entries of all rows, from the first one on: a row has four entries of two words, and bit 0
 * requests the step flag. Each program has its own. */
extern s32 row_entry_step_bits[];

/* set_entry_bit_flag at 0x800036D8. */
void set_flag_entry_has_bit(s32, s32);

#endif
