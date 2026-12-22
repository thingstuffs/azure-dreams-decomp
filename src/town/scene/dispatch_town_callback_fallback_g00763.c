/* Dispatch town callback fallback g00763. */
#include "town/data.h"
#include "town/scene/dispatch_town_callback_fallback_g00763.h"
#include "town/scene.h"

/* Runs the current town cell's callback, or installs shared buffer pointers when the callback is absent. */
void run_entry_callback_or_set_buffers(s32 value0, s32 value1)
{
    TownResourceContext *context = town_scene_root;
    s32 index = context->entry_index;
    CallbackEntry *entries = (CallbackEntry *)context->event_data;
    Callback callback;

    entries += index;
    callback = entries->callback;

    if (callback == 0) {
        set_shared_buffer_pointers(value0, value1);
        return;
    }
    callback();
}

void set_shared_buffer_pointers(s32 unused0, s32 unused1) {
    D_800174D8 = scene_fallback_object_set_data;
    town_scene_root->position->default_script = scene_fallback_default_script;
}
