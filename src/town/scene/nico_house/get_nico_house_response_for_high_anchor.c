#include "common.h"
#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "town/scene.h"
#include "town/scene/nico_house_scene_data.h"

/* Returns Nico's house script for ID 11 or 28 when the scene anchor is more than 47 units up, else 0. */
u8 *get_nico_house_response_for_high_anchor(s32 id) {
    u8 *special_data;

    special_data = NULL;
    if (get_scene_anchor_z() < -0x2F) {
        if (id == TOWN_PERSON_NICO) {
            special_data = nico_house_low_value_entry_11_response;
        } else if (id == TOWN_PERSON_NICOS_DAD) {
            special_data = nico_house_nicos_dad_low_value_script;
        }
    }
    return special_data;
}
