/* Dispatch town callback fallback g00763.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80774928.
 */
#include "town/scene/dispatch_town_callback_fallback_g00763.h"
#include "town/scene.h"

/* Runs the current town cell's callback, or installs shared buffer pointers when the callback is absent. */
void run_entry_callback_or_set_buffers(s32 value0, s32 value1)
{
    void *ptr;
    s32 callbackIndex;

    ptr = town_scene_root;

    callbackIndex = ((Rec_D_80016000 *)ptr)->entry_index;
    ptr = ((Rec_D_80016000 *)ptr)->event_data;
    ptr = (u8 *)ptr + callbackIndex * sizeof(CallbackEntry);
    ptr = *(void **)ptr;

    if (ptr == 0) {
        set_shared_buffer_pointers(value0, value1);
        return;
    }
    ((Callback)ptr)();
}

void set_shared_buffer_pointers(s32 unused0, s32 unused1) {
    D_800174D8 = D_80017404;
    town_scene_root->position->default_script = D_8001770A;
}
