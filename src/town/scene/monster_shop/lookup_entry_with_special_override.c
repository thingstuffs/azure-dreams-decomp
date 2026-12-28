#include "shared/town_person_ids.h"
#include "modules/town_ovl_5ff1d0.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/data.h"

/* Returns the monster shop response for the speaker; the Master gets an override once the entry's flag is set. */
s32 *lookup_entry_with_special_override(SceneObjectSet *lookup_key, s32 unused, s32 person_id) {
    s32 *entry;

    entry = update_entry_flags_and_get_response(&monster_shop_special_override_response_entries, monster_shop_required_entry_flags, lookup_key, person_id);
    if (resolve_entry_flag(&monster_shop_special_override_response_entries, lookup_key, person_id) != 0) {
        if (person_id == TOWN_PERSON_MASTER) {
            entry = &monster_shop_entry_38_override_response;
        }
    }
    return entry;
}
