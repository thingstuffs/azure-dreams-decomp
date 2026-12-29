#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/choice_data.h"

#include "town/scene.h"
#include "town/data.h"

/* Return null for the player. For others, index by scene_choice_index in the first-use table once and the repeat
 * table thereafter. */
u8 *select_first_or_later_use_value(s32 unused_0, s32 unused_1, s32 person_id) {
    u8 **repeat_table;

    if (person_id == TOWN_PERSON_PLAYER) {
        return return_zero_event_value(scene_choice_index);
    }
    if (town_repeat_value_selected == 0) {
        u8 **first_table = scene_choice_first_use_pointers;

        town_repeat_value_selected = 1;
        return first_table[scene_choice_index];
    }
    repeat_table = scene_choice_repeat_use_pointers;
    return repeat_table[scene_choice_index];
}
