#include "town/data.h"
#include "town/scene/attach_scene_event_data_and_run_callback.h"
#include "town/scene.h"
#include "town/scene/hooks.h"
#include "town/scene/terminal_choice_hook.h"

/* Sets up the home bath scene: its default script, its object sets and p_came_set(2). */
void init_home_bath_scene(void)
{
    TownResourceContext *root = town_scene_root;

    root->position->default_script = scene_default_script;
    home_bath_active_sets = home_bath_object_set_data;
    root->services->p_came_set(2);
}
/* The only choice of the object sets above. */
SceneChoice scene_terminal_choices[1] = {
    { func_800161E4, func_800161DC, home_bath_terminal_spawn_entries, 0, 0 },
};
