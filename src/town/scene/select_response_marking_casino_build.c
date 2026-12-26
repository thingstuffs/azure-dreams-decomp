#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"
#include "town/data.h"


/* Set the casino-build flag, then apply the selected entry position. */
void *select_response_marking_casino_build(SceneObjectSet *input_value, s32 unused, s32 extra_value) {
    set_script_flag_bit(F_casino_build);
    return apply_entry_position(casino_build_response_entries, sbs18_choice_position_flags, input_value, extra_value);
}
