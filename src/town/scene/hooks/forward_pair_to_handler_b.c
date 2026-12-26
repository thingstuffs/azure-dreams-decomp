#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Calls process_checked_entry with object, entry_index and returns its result. */
s32 forward_pair_to_handler_b(SceneObjectSet *set, s32 entry_index) { return process_checked_entry(set, entry_index); }
