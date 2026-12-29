#ifndef INCLUDE_TOWN_SCENE_ENTRY_CONDITIONS_H
#define INCLUDE_TOWN_SCENE_ENTRY_CONDITIONS_H

#include "common.h"

typedef struct {
    s16 flag_ids[4];
} EntryConditionValues;

typedef s32 (*EntryConditionCallback)(s32);
typedef struct {
    EntryConditionCallback callback[4];
} EntryConditionCallbacks;

/* Three flag ids and a zero sentinel, then four possible continuations. */
typedef struct EntryConditionTable {
    EntryConditionValues tests;
    EntryConditionCallbacks branches;
} EntryConditionTable;

s32 scene_condition_false_b(void);
s32 scene_condition_false_c(void);
s32 scene_condition_false_d(void);
s32 scene_condition_false_e(void);
s32 scene_condition_false_f(void);
s32 scene_condition_false_g(void);
s32 scene_condition_false_h(void);
s32 scene_condition_false_i(void);

/* Page 1: flags to test and the routine for the first that is clear, the last one when all are set.
 * Each program has its own. */
extern const EntryConditionTable page_1_flag_branch_table;
/* Page 2: flags to test and the routine for the first that is clear, the last one when all are set.
 * Each program has its own. */
extern const EntryConditionTable page_2_flag_branch_table;
extern const EntryConditionTable page_2_flag_branch_table;
extern const EntryConditionTable page_1_flag_branch_table;
extern const EntryConditionCallback devkit_stage_row_callbacks[2];
extern const s8 devkit_stage_row_callback_indices[];
#endif
