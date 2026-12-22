#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/variant_responses.h"
#include "town/scene/flag_override_entries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"

extern u8 D_8001ABCC[];

/* Looks up an entry and applies conditional overrides for variants 45 through 47. */
void *lookup_variant_with_flag_overrides(TownObjectSet *entry_id, s32 unused, s32 variant_id)
{
    void *default_result;

    default_result = apply_entry_position(grandpa_house_flag_override_response_entries, grandpa_house_required_entry_flags, entry_id, variant_id);

    if (variant_id == 45 && resolve_entry_flag(grandpa_house_flag_override_response_entries, entry_id, 45)) {
        clear_script_flag_bit(F_sbs35_pad03);
        return grandpa_variant_45_pad03_clear_response;
    }
    if (variant_id == 46 && resolve_entry_flag(grandpa_house_flag_override_response_entries, entry_id, 46)) {
        return D_8001ABCC;
    }
    if (variant_id == 47 && resolve_entry_flag(grandpa_house_flag_override_response_entries, entry_id, 47)) {
        return grandpa_variant_47_flag_response;
    }
    return default_result;
}
