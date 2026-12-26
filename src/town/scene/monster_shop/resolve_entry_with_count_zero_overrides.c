#include "shared/town_person_ids.h"
#include "town/scene/position_entries.h"
#include "town/scene/monster_shop_entries.h"
#include "town/scene/flags.h"
#include "modules/town_ovl_5ff1d0.h"
#include "town/player.h"
#include "town/scene.h"
#include "town/data.h"


void *resolve_entry_with_count_zero_overrides(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *result = apply_entry_position(monster_shop_count_zero_response_entries, monster_shop_required_entry_flags, set, person_id);

    if (resolve_entry_flag(monster_shop_count_zero_response_entries, set, person_id) && person_id == TOWN_PERSON_MASTER) {
        result = monster_shop_count_zero_entry_38_response;
    }
    if (get_deepest_floor() == 0) {
        if (person_id == TOWN_PERSON_HUNTER_52) {
            result = monster_shop_count_zero_52_response;
        } else if (person_id == TOWN_PERSON_HUNTER_53) {
            result = monster_shop_count_zero_53_response;
        } else if (person_id == TOWN_PERSON_HUNTER_54) {
            result = monster_shop_count_zero_54_response;
        }
    }
    return result;
}
