#include "town/scene/event.h"
#include "town/scene/theater_event_data.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"


/* Apply the stored global pair, then process the requested entry with the supplied value. */
void *apply_stored_pair_and_look_up_entry(TownObjectSet *context, s32 unused, s32 lookup_key) {
    forward_stored_pair();
    return lookup_entry_value_and_set_flag(&theater_stored_pair_response_entries, context, lookup_key);
}
