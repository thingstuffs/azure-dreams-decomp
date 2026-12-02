#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/scene.h"
#include "town/scene/flags.h"

extern s32 library_entry_count_response_entries;
extern s32 D_80019A30;

/* Updates shared state and increments the current table entry if the selector-10 check returns zero. */
s32 *apply_entry_values_and_count_entry(TownObjectSet *value, s32 unused, s32 selector) {
    Rec_D_80016000 *context;
    u8 *entry;
    s32 *count_ptr;
    u8 **table_ptr;
    u32 entry_offset;

    apply_entry_keyed_values(&library_entry_count_response_entries, value, selector);
    if (selector == 10 && resolve_entry_flag(&library_entry_count_response_entries, value, 10) == 0) {
        context = town_scene_root;
        count_ptr = (s32 *)((u8 *)context + 8);
        table_ptr = (u8 **)((u8 *)context + 0x40);
        entry_offset = *count_ptr * 8;
        entry = (u8 *)(entry_offset + (unsigned long)*table_ptr);

        *entry += 1;
    }
    return &D_80019A30;
}
