#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"

/* Passes context and entry_index to process_checked_entry. */
void forward_to_process_checked_entry(TownObjectSet *set, s32 entry_index) {
    process_checked_entry(set, entry_index);
}
