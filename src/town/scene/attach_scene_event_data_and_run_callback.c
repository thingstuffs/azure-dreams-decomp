#include "town/data.h"
#include "town/scene/attach_scene_event_data_and_run_callback.h"
#include "town/scene.h"
#include "town/scene/hooks.h"
#include "town/scene/terminal_choice_hook.h"

/* Attach the global data pointers and invoke the state callback with mode 2. */
void attach_scene_event_data_and_run_callback(void)
{
    TownResourceContext *state = town_scene_root;
    TownServiceTable *callback_base;

    state->position->default_script = scene_event_data;
    callback_base = state->services;
    home_bath_active_sets = &home_bath_object_set_data;
    /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
    do {
        (*(void (**)(s32, void *))((u8 *)callback_base + 0x28C))(2, state);
    } while (0);
}
/* One complete terminal choice; the next scene object begins at +0x84. */
TownTerminalChoice D_80016074[1] = {
    { func_800161E4, func_800161DC, home_bath_terminal_spawn_entries, 0, 0 },
};
