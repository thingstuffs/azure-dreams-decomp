#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"
#include "town/scene/theater_event_data.h"


/* Set F_sbs11_pad36 and return the address of theater_pad36_script. */
u8 *set_sbs11_pad36_get_buffer(void) {
    set_script_flag_bit(F_sbs11_pad36);
    return theater_pad36_script;
}
