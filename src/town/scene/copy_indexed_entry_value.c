#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/choice_data.h"



extern SceneChoiceValue D_800164D0;

/* Copies the indexed entry's value to the shared destination and returns it. */
SceneChoiceValue *copy_indexed_entry_value(s32 index) {
    SceneChoiceValue *destination = &D_800164D0;

    destination->value = town_indexed_values[index].value;
    return destination;
}
