/* Dispatch town callback fallback g00763. */
#include "town/data.h"
#include "town/scene/dispatch_town_callback_fallback_g00763.h"
#include "town/scene.h"

/* Run the current town progress entry's next step. If none is set, install the fallback object sets and default
 * script. */
void run_entry_callback_or_set_buffers(s32 value0, s32 value1) {
    TownResourceContext *context = town_scene_root;
    s32 index = context->entry_index;
    TownProgressEntry *entries = context->event_data;
    void (*next_step)(void);

    entries += index;
    next_step = entries->next_step;
    if (next_step == NULL) {
        install_fallback_sets_and_default_script(value0, value1);
        return;
    }
    next_step();
}

void install_fallback_sets_and_default_script(s32 unused0, s32 unused1) {
    scene_fallback_active_sets = scene_fallback_object_set_data;
    town_scene_root->position->default_script = scene_fallback_default_script;
}
