#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Pass the context and entry index to process_checked_entry. */
void forward_entry_index(TownObjectSet *context, s32 entry_index) {
    process_checked_entry(context, entry_index);
}
