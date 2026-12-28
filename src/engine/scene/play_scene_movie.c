#include "ovmovie.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"

/* Plays the movie and goes to the next dispatch entry; if that is no movie, loads entry 0's files and drops cached
 * sprite resources. */
void play_scene_movie(void) {
    DispatchResourceRecord *dispatch_entry;

    dispatch_entry = &dispatch_resource_records[runtime_dispatch_state.current_entry];
    play_selected_movie_and_restore_display();
    runtime_dispatch_state.next_entry = dispatch_entry->next_entry;
    save_previous_scene_and_load_next();

    dispatch_entry = &dispatch_resource_records[runtime_dispatch_state.current_entry];
    if (dispatch_entry->mode != SCENE_CATEGORY_MOVIE) {
        load_dispatch_entry_files(0);
        invalidate_monster_status_cache();
    }
}
