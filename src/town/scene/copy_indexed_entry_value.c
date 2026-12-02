#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/choice_data.h"



extern SceneChoiceValue scene_copied_choice_value;

/* Copies the indexed entry's value to the shared destination and returns it. */
SceneChoiceValue *copy_indexed_entry_value(s32 index) {
    SceneChoiceValue *destination = &scene_copied_choice_value;

    destination->value = town_indexed_values[index].value;
    return destination;
}
