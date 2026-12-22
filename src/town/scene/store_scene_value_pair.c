#include "town/data.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"


/* Store the supplied values in theater_saved_choice_row and theater_saved_choice_index. */
void store_scene_value_pair(s32 first_value, s32 second_value) {
    theater_saved_choice_row = first_value;
    theater_saved_choice_index = second_value;
}
