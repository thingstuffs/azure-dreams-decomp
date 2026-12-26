#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

void *apply_scene_entry_position(SceneObjectSet *set, s32 type, s32 selection)
{
    return apply_entry_position(sbs17_choice_position_entries, sbs17_choice_position_flags, set, selection);
}
