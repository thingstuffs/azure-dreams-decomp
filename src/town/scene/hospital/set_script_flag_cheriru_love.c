#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"


/* Sets Ft_cheriru_love. */
void set_script_flag_cheriru_love(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(Ft_cheriru_love);
}
