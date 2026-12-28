#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

void set_rain_delete_flag(void) {
    set_script_flag_bit(F_tw_rain_del);
}
