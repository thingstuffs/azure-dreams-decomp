#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"

extern s16 sbs18_choice_position_flags[];

/* Call func_800176A0(0x12C7), then forward the inputs to func_80016C64 with D_8001798C and sbs18_choice_position_flags. */
void select_response_marking_casino_build(TownObjectSet *input_value, s32 unused, s32 extra_value) {
    set_script_flag_bit(F_casino_build);
    apply_entry_position(D_8001798C, sbs18_choice_position_flags, input_value, extra_value);
}
