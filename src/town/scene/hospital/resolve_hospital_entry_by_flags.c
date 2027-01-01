#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/clinic_scene_data.h"

/* With F_shospital_first set, the built hospital takes priority over the event replies. Use the default table if neither applies or F_shospital_first is clear. */
u8 *resolve_hospital_entry_by_flags(SceneObjectSet *set, s32 unused, s32 selection) {
    if (get_script_flag_mask(F_shospital_first)) {
        if (get_script_flag_mask(F_shospital_build)) {
            return update_entry_flags_and_get_response(hospital_built_entries, hospital_required_entry_flags, set,
                                                       selection);
        }
        if (get_script_flag_mask(Fr_shospital_01)) {
            return update_entry_flags_and_get_response(hospital_event_override_entries, hospital_required_entry_flags,
                                                       set, selection);
        }
        if (!get_script_flag_mask(F_shospital_first_hush) &&
            get_script_flag_mask(F_sbs15_top) && !get_script_flag_mask(F_sbs15_pad00)) {
            return update_entry_flags_and_get_response(hospital_event_override_entries, hospital_required_entry_flags,
                                                       set, selection);
        }
    }
    return update_entry_flags_and_get_response(hospital_default_entries, hospital_required_entry_flags, set, selection);
}
