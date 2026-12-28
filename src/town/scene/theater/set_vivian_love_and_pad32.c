#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"


void set_vivian_love_and_pad32(void) {
    set_script_flag_bit(Ft_vivian_love);
    set_script_flag_bit(F_sbs11_pad32);
}
