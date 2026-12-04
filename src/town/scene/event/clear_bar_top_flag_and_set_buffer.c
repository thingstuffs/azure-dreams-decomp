#include "town/scene/event_buffer_data.h"
#include "script_symbols.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene/event.h"
#include "town/player/state.h"
extern M2C_UNK D_8001AFB8;

/* Clears F_bar_top and points the response slot at the fixed buffer. */
void clear_bar_top_flag_and_set_buffer(void) {
    clear_script_flag_bit(F_bar_top);
    D_8001B170 = &D_8001AFB8;
}
