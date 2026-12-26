#include "common.h"
#include "town/scene.h"

struct SceneObjectSet;

/* Calls set_dispatch_mode_two with object, entry_index and returns its result. */
s32 build_record_state_calling_state(SceneObjectSet *set, s32 entry_index) { return process_checked_entry(set, entry_index); }
