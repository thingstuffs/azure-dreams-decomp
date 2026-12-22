#ifndef INCLUDE_TOWN_SCENE_ENTRY_CONDITIONS_H
#define INCLUDE_TOWN_SCENE_ENTRY_CONDITIONS_H

#include "common.h"

typedef struct {
    s16 value[4];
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

extern u8 D_000008D8[];
extern s16 *scene_flag_list_pointers_b[];
extern s16 *scene_flag_list_pointers[];
extern const EntryConditionTable devkit_first_failed_entry_conditions;
extern const EntryConditionTable devkit_first_failed_entry_conditions_b;
extern const EntryConditionTable indexed_failed_test_conditions;
extern const EntryConditionTable devkit_first_failure_conditions;
#endif
