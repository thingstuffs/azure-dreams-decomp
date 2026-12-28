/* Event counter reset and threshold */
#include "town/scene.h"
#include "town/scene/theater_event_data.h"

/* Private declarations retained from the member sources. */
/* Event counter reset and threshold */

#include "common.h"
#include "script_symbols.h"
#include "town/player/script_flags.h"

#include "town/scene/history.h"

/* Set F_sbs11_pad02, clear F_sbs11_pad31, pad28 and pad29 and zero the theater event counter. */
void reset_sbs11_flags_and_counter(void) {
    set_script_flag_bit(F_sbs11_pad02);
    clear_script_flag_bit(F_sbs11_pad31);
    clear_script_flag_bit(F_sbs11_pad28);
    clear_script_flag_bit(F_sbs11_pad29);
    theater_sbs11_event_counter[0] = 0;
}

/* Increment the counter and report whether it has reached three. */
s32 count_event_and_check_three_reached(void) {
    s32 count;

    count = theater_sbs11_event_counter[0] + 1;
    theater_sbs11_event_counter[0] = count;
    return count >= 3;
}
