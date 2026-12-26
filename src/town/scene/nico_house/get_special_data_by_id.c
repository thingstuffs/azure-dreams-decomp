#include "common.h"
#include "town/scene/record_queries.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/nico_house_scene_data.h"

/* Returns fixed data for IDs 0xB and 0x1C when the lookup is below -47; otherwise returns NULL. */
u8 *get_special_data_by_id(s32 id)
{
    u8 *special_data;
    special_data = 0;
    if (get_current_nested_record_value() < -0x2F) {
        if (id == 0xB) special_data = nico_house_choice_eleven_low_value_script;
        else if (id == 0x1C) special_data = nico_house_choice_twenty_eight_low_value_script;
    }
    return special_data;
}
