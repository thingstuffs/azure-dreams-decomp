#include "common.h"
#include "town/scene/theater_record_data.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"
/* Returns the theater's record value response for the key and sets the entry flag of the set. */
void *apply_scene_record_value(SceneObjectSet *set, s32 unused, s32 lookup_key)
{
    return lookup_entry_value_and_set_flag(theater_record_value_response_entries, set, lookup_key);
}
