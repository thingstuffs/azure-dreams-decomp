#include "town/scene/dispatch.h"
#include "town/scene/uncle_house_flags.h"
#include "town/scene/uncle_house_entries.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Passes the value and line to the handler with its fixed data tables. */
void *apply_uncle_house_entry(SceneObjectSet *set, s32 unused, s32 line) {
    return update_entry_flags_and_get_response(uncle_house_entry_response_entries, uncle_house_required_entry_flags, set, line);
}
