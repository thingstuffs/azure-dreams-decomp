#include "common.h"
#include "town/scene.h"
#include "modules/town_ovl_3fe0d0_p00.h"

struct SceneObjectSet;

/* Predicate of the first choice in the choice tables of the pool and the museum: func_80017D48 is apply_choice_flag_if_entry_flagged there. */
s32 process_first_choice(SceneObjectSet *set, s32 entry_index) { return func_80017D48(set, entry_index); }
