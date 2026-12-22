#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/state_data.h"

#include "town/data.h"
extern s32 D_80019A30;

/* Updates shared state and increments the current table entry if the selector-10 check returns zero. */
s32 *apply_entry_values_and_count_entry(TownObjectSet *set, s32 unused, s32 selector) {
    TownResourceContext *context;
    TownEntryStatus *entries;

    apply_entry_keyed_values(&library_entry_count_response_entries, set, selector);
    if (selector == 10 && resolve_entry_flag(&library_entry_count_response_entries, set, 10) == 0) {
        context = town_scene_root;
        entries = (TownEntryStatus *)context->event_data;
        entries[context->entry_index].ready_count++;
    }
    return &D_80019A30;
}
