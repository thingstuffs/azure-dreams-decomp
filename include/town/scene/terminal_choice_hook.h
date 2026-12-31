#ifndef TOWN_SCENE_TERMINAL_CHOICE_HOOK_H
#define TOWN_SCENE_TERMINAL_CHOICE_HOOK_H

#include "town/scene/object.h"

/* The predicate and the text of the only choice in two scenes of the home; each returns 0 and reads no argument. */
s32 terminal_choice_predicate_return_zero(SceneObjectSet *set, s32 choice_index);
u8 *terminal_choice_text_return_zero(SceneObjectSet *set, s32 choice_index, s32 slot);

#endif
