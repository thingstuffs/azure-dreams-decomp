#include "town/scene/event_lookup_data.h"
#include "town/scene/flags/low_id_required_data.h"
#include "common.h"
#include "town/scene.h"

extern s32 resolve_entry_flag(void *entry_table, s32 entry_id, s32 entry_type); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
extern void *apply_entry_position(void *entry_table, void *aux_table, s32 entry_id, s32 entry_type); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */

/* Returns a direct lookup result or a table entry, with a special case for type 0xB. */
void *select_response_with_low_id_override(s32 entry_id, s32 unused, s32 entry_type)
{
    void *result;
    u8 *entry_table;

    result = get_special_data_for_low_value_id(entry_type);
    if (result != 0) {
        return result;
    }

    entry_table = D_800189FC;
    result = apply_entry_position(entry_table, nico_house_low_id_required_flags, entry_id, entry_type);
    if ((entry_type == 0xB) && (resolve_entry_flag(entry_table, entry_id, 0xB) != 0)) {
        return D_8001ABA0;
    }
    return result;
}
