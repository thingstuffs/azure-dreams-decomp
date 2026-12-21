#include "script_symbols.h"
#include "shared/town_pointees.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Decrement the countdown and invoke handler 0x5FF when it reaches zero. */
void tick_town_event_countdown(void) {
    u8 countdown;
    TownProgressEntry *countdown_record;

    countdown_record = &town_scene_root->event_data[TOWN_EVENT_CURSOR_ENTRY];
    countdown = countdown_record->event_countdown - 1;
    countdown_record->event_countdown = countdown;
    if (!(countdown & 0xFF)) {
        set_script_flag_bit(F_sbs13_pad06);
    }
}
