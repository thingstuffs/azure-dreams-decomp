#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/clinic_scene_data.h"


void *resolve_hospital_entry_by_flags(TownObjectSet *context, s32 unused, s32 selection) {
    if (get_script_flag_mask(F_shospital_first)) {
        if (get_script_flag_mask(F_shospital_build)) {
            return apply_entry_position(hospital_built_entries, hospital_entry_context, context, selection);
        }
        if (get_script_flag_mask(Fr_shospital_01)) {
            return apply_entry_position(hospital_event_override_entries, hospital_entry_context, context, selection);
        }
        if (!get_script_flag_mask(F_shospital_first_hush) &&
            get_script_flag_mask(F_sbs15_top) && !get_script_flag_mask(F_sbs15_pad00)) {
            return apply_entry_position(hospital_event_override_entries, hospital_entry_context, context, selection);
        }
    }
    return apply_entry_position(hospital_default_entries, hospital_entry_context, context, selection);
}
