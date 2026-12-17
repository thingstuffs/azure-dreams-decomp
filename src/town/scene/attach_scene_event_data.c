#include "common.h"
#include "town/scene.h"
#include "town/scene/hooks.h"
#include "town/scene/dispatch.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/terminal_choice_hook.h"
extern void *D_800174E0;
extern s32 D_80016084;
extern u8 scene_event_data[];
void attach_scene_event_data(void) {
    D_800174E0 = &D_80016084;
    town_scene_root->position->default_script = scene_event_data;
}
/* One complete terminal choice; the next scene object begins at +0x84. */
TownTerminalChoice D_80016074[1] = {
    { func_800161E4, func_800161DC, D_80017760, 0, 0 },
};
