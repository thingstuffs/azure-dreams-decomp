#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"
#include "town/data.h"

/* Set F_casino_build, then return the casino build response for the selection. */
u8 *select_response_marking_casino_build(SceneObjectSet *set, s32 unused, s32 person_id) {
    set_script_flag_bit(F_casino_build);
    return update_entry_flags_and_get_response(casino_build_response_entries, sbs18_choice_position_flags, set,
                                               person_id);
}
