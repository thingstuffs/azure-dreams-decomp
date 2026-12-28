#include "script_symbols.h"
#include "shared/town_pointees.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Count the event entry's event_countdown down and set F_sbs13_pad06 when its low byte reaches zero. */
void tick_town_event_countdown(void) {
    TownProgressEntry *countdown_record;

    countdown_record = &town_scene_root->event_data[TOWN_EVENT_CURSOR_ENTRY];
    countdown_record->progress.event_countdown--;
    if (!(countdown_record->progress.event_countdown & 0xFF)) {
        set_script_flag_bit(F_sbs13_pad06);
    }
}
