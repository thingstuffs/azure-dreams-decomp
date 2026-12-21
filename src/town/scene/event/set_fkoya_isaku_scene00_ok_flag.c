#include "town/player.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"

/* Calls set_script_flag_bit with the constant 0x145F. */
void set_fkoya_isaku_scene00_ok_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(Ftt_fkoya_isaku_scene00_ok);
}
