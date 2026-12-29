#ifndef TOWN_SCENE_DISPATCH_TOWN_CALLBACK_FALLBACK_G00763_H
#define TOWN_SCENE_DISPATCH_TOWN_CALLBACK_FALLBACK_G00763_H
/* dispatch town callback fallback g00763. Shared declarations. */

#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"
#include "town/scene/object.h"

extern SceneObjectSet *scene_fallback_active_sets;

void run_entry_callback_or_set_buffers(s32 value0, s32 value1);
void install_fallback_sets_and_default_script(s32 unused0, s32 unused1);

#endif
