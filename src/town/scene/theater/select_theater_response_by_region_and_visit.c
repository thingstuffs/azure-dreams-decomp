#include "town/scene/record_queries.h"
#include "town/scene/theater_first_response.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/theater_event_data.h"

#include "shared/object_node.h"

/* Return the in-region response immediately. Outside the region update the first dependency, give the first reply
 * once using F_sbs11_pad30, then choose later replies by the repeat flag. */
u8 *select_theater_response_by_region_and_visit(SceneObjectSet *set, s32 unused, s32 unused_person_id) {
    const TownFlagDependency *dependency;

    if (is_player_in_target_region() != 0) {
        return theater_in_region_response;
    }

    dependency = set->flag_dependencies;
    update_dependent_script_flags(dependency->source_flag, dependency->repeat_flag, dependency->target_flag);

    if (get_script_flag_mask(F_sbs11_pad30) == 0) {
        set_script_flag_bit(F_sbs11_pad30);
        return theater_first_entry_response;
    }

    dependency = set->flag_dependencies;
    if (get_script_flag_mask(dependency->repeat_flag) == 0) {
        return theater_position_flag_clear_response;
    }

    return theater_position_flag_set_response;
}
