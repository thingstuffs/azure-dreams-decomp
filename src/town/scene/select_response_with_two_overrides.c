#include "town/scene/record_queries.h"
#include "town/scene/flags/variant_45_data.h"
#include "town/scene/flags/variant_responses.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene.h"

#include "shared/object_node.h"
#include "modules/town_ovl_64f118.h"
#include "town/scene/entry_flag_queries.h"

/* Looks up an entry and substitutes special results for codes 0x2D and 0x2F. */
void *select_response_with_two_overrides(TownObjectSet *input, s32 unused_1, s32 input_code, s32 unused_3) {
    void *lookup_data;
    s32 code;
    void *result;

    code = input_code;
    lookup_data = &grandpa_house_two_override_response_entries;

    result = apply_entry_position(lookup_data, grandpa_house_required_entry_flags, input, code);
    if (code == 0x2D) {
        if (resolve_entry_flag(lookup_data, input, 0x2D) != 0) {
            return grandpa_variant_45_flag_response;
        }
    }
    if (code == 0x2F) {
        if (resolve_entry_flag(&grandpa_house_two_override_response_entries, input, 0x2F) != 0) {
            return grandpa_variant_47_flag_response;
        }
    }
    return result;
}
