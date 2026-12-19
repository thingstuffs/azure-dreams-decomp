#include "common.h"
#include "town/scene/theater_record_data.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"


/* Looks up the record code response entry for the key and sets its flag. */
void *apply_record_code_from_d_80018e30_table(TownObjectSet *context, s32 unused, s32 lookup_key)
{
    return lookup_entry_value_and_set_flag(&theater_record_code_response_entries, context, lookup_key);
}
