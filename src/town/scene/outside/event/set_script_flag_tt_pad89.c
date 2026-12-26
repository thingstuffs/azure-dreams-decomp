#include "town/player.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/script_flags.h"

/* Calls set_script_flag_bit with the fixed argument 0xD8A. */
void set_script_flag_tt_pad89(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(Ftt_pad89);
}
