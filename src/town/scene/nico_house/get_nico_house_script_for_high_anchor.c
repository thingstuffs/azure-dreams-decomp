#include "common.h"
#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/nico_house_scene_data.h"

/* Returns fixed data for IDs 0xB and 0x1C when the lookup is below -47; otherwise returns NULL. */
u8 *get_nico_house_script_for_high_anchor(s32 id) {
    u8 *special_data;
    special_data = NULL;
    if (get_scene_anchor_z() < -0x2F) {
        if (id == TOWN_PERSON_NICO) special_data = nico_house_nico_low_value_script;
        else if (id == TOWN_PERSON_NICOS_DAD) special_data = nico_house_nicos_dad_low_value_script;
    }
    return special_data;
}
