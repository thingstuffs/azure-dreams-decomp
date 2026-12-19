#include "common.h"
#include "town/scene/theater_record_data.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"
/* Looks up the record value response entry for the key and sets its flag. */
void *apply_scene_record_value(TownObjectSet *context, s32 unused, s32 lookup_key)
{
    return lookup_entry_value_and_set_flag(&theater_record_value_response_entries, context, lookup_key);
}
