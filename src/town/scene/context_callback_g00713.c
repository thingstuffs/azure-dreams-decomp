#include "town/data.h"
/* Dispatch context callbacks and initialize entry tables. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8047E130. */
#include "town/scene/context_callback_g00713.h"
#include "town/scene.h"
#include "modules/town_ovl_3fe0d0_p00.h"

void run_entry_callback_or_default(s32 value0, s32 value1)
{
    SceneCallType2 callback;

    callback = ((CallbackEntry *)town_scene_root->event_data)[town_scene_root->entry_index].callback;
    if (callback == 0) {
        install_entry_tables_and_next_step(value0, value1);
    } else {
        callback();
    }
}

void install_entry_tables_and_next_step(s32 unused_a, s32 unused_b) {
    Rec_D_80016000 *context;

    birth_step_data_slot._0 = &birth_initial_step_data[0];
    context = town_scene_root;
    context->position->default_script = &birth_default_script[0];
    ((CallbackEntry *)context->event_data)[context->entry_index].callback = install_floor_event_counter_context;
}
