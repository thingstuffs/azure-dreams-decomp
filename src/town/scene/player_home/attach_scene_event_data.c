#include "common.h"
#include "town/scene.h"
#include "town/scene/hooks.h"
#include "town/scene/dispatch.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/terminal_choice_hook.h"
#include "town/data.h"
#include "town/scene/event_buffer_data.h"
void attach_scene_event_data(void) {
    scene_event_script_active_sets = scene_event_script_set_data;
    town_scene_root->position->default_script = scene_default_script;
}
/* The only choice of the object sets above. */
SceneChoice scene_terminal_choices[1] = {
    { terminal_choice_predicate_return_zero, terminal_choice_text_return_zero, scene_event_terminal_spawn_entries, 0, 0 },
};
