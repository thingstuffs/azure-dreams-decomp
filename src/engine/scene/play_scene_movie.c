#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"



extern void play_selected_movie_and_restore_display(void);

/* Refreshes dispatch state and resets it unless the resulting entry has type 4. */
void play_scene_movie(void) {
    DispatchResourceRecord *dispatch_entry;

    dispatch_entry = &dispatch_resource_records[runtime_dispatch_state.current_entry];
    play_selected_movie_and_restore_display();
    runtime_dispatch_state.next_entry = dispatch_entry->next_entry;
    scene_save_previous_mode_and_reset_callbacks();

    dispatch_entry = &dispatch_resource_records[runtime_dispatch_state.current_entry];
    if (dispatch_entry->mode != 4) {
        load_dispatch_entry_files(0);
        invalidate_four_sprite_resource_slots();
    }
}
