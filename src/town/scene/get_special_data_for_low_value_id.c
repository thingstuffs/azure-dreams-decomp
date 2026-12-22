#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"
#include "town/scene/nico_house_scene_data.h"


/* Returns special data for IDs 11 and 28 when their value is below -47. */
u8 *get_special_data_for_low_value_id(s32 id) {
    u8 *special_data;

    special_data = 0;
    if (get_current_nested_record_value() < -0x2F) {
        if (id == 0xB) {
            special_data = nico_house_low_value_entry_11_response;
        } else if (id == 0x1C) {
            special_data = nico_house_choice_twenty_eight_low_value_script;
        }
    }
    return special_data;
}
