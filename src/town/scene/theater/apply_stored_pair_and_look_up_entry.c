#include "town/scene/event.h"
#include "town/scene/theater_event_data.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"


/* Flag the saved choice, look up the theater response by key, then set the supplied object set's entry flag and
 * return the response. */
u8 *apply_stored_pair_and_look_up_entry(SceneObjectSet *set, s32 unused, s32 lookup_key) {
    forward_stored_pair();
    return lookup_entry_value_and_set_flag(theater_stored_pair_response_entries, set, lookup_key);
}
