#include "town/data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event.h"
#include "town/scene/object/active_sets.h"


/* Selects the town map object sets, clears three flags, picks an event building unless Ftt_pad01 is set, and notes a
 * closed door and bar. */
void init_town_map_sets_building_and_doors(void) {
    active_object_sets = town_map_object_sets;
    clear_script_flag_bit(Ftt_pad33);
    clear_script_flag_bit(Ftt_pad69);
    clear_script_flag_bit(Ftt_pad70);
    if (get_script_flag_mask(Ftt_pad01) == 0) {
        choose_event_building();
    }
    town_map_door_closed = get_script_flag_mask(F_s24_door_open) == 0;
    town_map_bar_closed = get_script_flag_mask(F_sakaba_close) != 0;
}
