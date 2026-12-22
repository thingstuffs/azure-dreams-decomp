#include "common.h"
#include "town/scene.h"

struct TownObjectSet;

/* Calls func_80017D48 with object, entry_index and returns its result. */
s32 forward_to_func_80017d48(TownObjectSet *set, s32 entry_index) { return func_80017D48(set, entry_index); }
