#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"

extern s32 D_8001691C;
extern s32 *D_80019BB8;
extern u8 *scene_progress_event_entry;

/* Call process_history_entries_by_mode, then set the global pointer and base-derived value. */
void process_history_and_bind_pointers(s32 first_input, s32 second_input, s32 third_input) {
    Rec_D_80016000 *base;

    process_history_entries_by_mode();
    base = town_scene_root;
    D_80019BB8 = &D_8001691C;
    scene_progress_event_entry = (u8 *)base->event_data + 8;
}
