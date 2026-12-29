#ifndef TOWN_SCENE_CHOICE_CYCLE_DATA_H
#define TOWN_SCENE_CHOICE_CYCLE_DATA_H

#include "common.h"

typedef struct {
    s32 choices[4];
} SceneCycledChoiceTable;

extern SceneCycledChoiceTable scene_cycled_choice_values;
s32 get_cycled_four_entry_value(void);

#endif
