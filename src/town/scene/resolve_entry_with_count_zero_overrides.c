#include "town/scene/position_entries.h"
#include "town/scene/monster_shop_entries.h"
#include "town/scene/flags.h"
#include "modules/town_ovl_5ff1d0.h"
#include "town/player.h"
#include "town/scene.h"
#include "town/data.h"


void *resolve_entry_with_count_zero_overrides(TownObjectSet *context, s32 unused, s32 selection) {
    void *result = apply_entry_position(monster_shop_count_zero_response_entries, &monster_shop_required_entry_flags, context, selection);

    if (resolve_entry_flag(monster_shop_count_zero_response_entries, context, selection) && selection == 0x26) {
        result = monster_shop_count_zero_entry_38_response;
    }
    if (get_town_state_count() == 0) {
        if (selection == 0x34) {
            result = monster_shop_count_zero_52_response;
        } else if (selection == 0x35) {
            result = monster_shop_count_zero_53_response;
        } else if (selection == 0x36) {
            result = monster_shop_count_zero_54_response;
        }
    }
    return result;
}
