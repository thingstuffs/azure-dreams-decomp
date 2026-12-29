#include "script_symbols.h"
#include "town/scene/event.h"
#include "town/data.h"
#include "town/player/state.h"

/* Advances town_event_counter, going from 20 back to 9, and sets F_sbs42_pad14 when it is 8 or 20, clearing it
 * otherwise. */
void advance_town_event_counter(void)
{
    s16 next_count;

    next_count = town_event_counter + 1;
    town_event_counter = next_count;
    if (next_count >= 0x15) {
        town_event_counter = 9;
    }
    if ((town_event_counter == 8) || (town_event_counter == 0x14)) {
        set_script_flag_bit(F_sbs42_pad14);
        return;
    }
    clear_script_flag_bit(F_sbs42_pad14);
}
