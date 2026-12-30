#include "shared/town_person_ids.h"
#include "modules/town_ovl_5ff1d0.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/position_entries.h"

/* Returns the monster shop response for the speaker; the Master gets an override once the entry's flag is set. */
u8 *select_response_with_master_override(SceneObjectSet *set, s32 unused, s32 person_id) {
    u8 *entry;

    entry = update_entry_flags_and_get_response(monster_shop_special_override_response_entries,
                                                monster_shop_required_entry_flags, set, person_id);
    if (resolve_entry_flag(monster_shop_special_override_response_entries, set, person_id) != 0) {
        if (person_id == TOWN_PERSON_MASTER) {
            entry = monster_shop_entry_38_override_response;
        }
    }
    return entry;
}
