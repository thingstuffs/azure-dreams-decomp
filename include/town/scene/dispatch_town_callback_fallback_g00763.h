#ifndef TOWN_SCENE_DISPATCH_TOWN_CALLBACK_FALLBACK_G00763_H
#define TOWN_SCENE_DISPATCH_TOWN_CALLBACK_FALLBACK_G00763_H
/* Run the current entry's next step or install the fallback object sets and script. */

#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"
#include "town/scene/object.h"

extern SceneObjectSet *scene_fallback_active_sets;

void run_entry_callback_or_set_buffers(s32 value0, s32 value1);
void install_fallback_sets_and_default_script(s32 unused0, s32 unused1);

#endif
