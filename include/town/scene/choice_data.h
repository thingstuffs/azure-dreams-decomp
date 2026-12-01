#ifndef TOWN_SCENE_CHOICE_DATA_H
#define TOWN_SCENE_CHOICE_DATA_H

#include "common.h"

/* Selected town scene choice at 0x80019BB4. */
extern s32 scene_choice_index;

typedef struct SceneChoiceValue {
    s32 unk0[8];
    s32 value;
} SceneChoiceValue;

SceneChoiceValue *copy_indexed_entry_value(s32 index);

extern void *choice_response_pointers[];
extern u8 variant_default_response[];
#endif
