#include "town/data.h"
/* Puts the event cycle back to its start (object sets, index and script flags) and steps its index modulo eight. */
#include "town/scene/grandpa_house/event_cycle_and_random_flags.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Restarts the event cycle and rolls its flags: F_sbs35_pad01 and pad02 are each set one time in four, pad03 when
 * both are. */
void reset_event_cycle_and_roll_sbs35_flags(void) {
    event_cycle_active_object_sets = event_cycle_initial_object_sets;
    town_event_cycle_index = 0;

    if (town_scene_root->services->rand_sn(4) != 0) {
        clear_script_flag_bit(F_sbs35_pad01);
    } else {
        set_script_flag_bit(F_sbs35_pad01);
    }

    if (town_scene_root->services->rand_sn(4) != 0) {
        clear_script_flag_bit(F_sbs35_pad02);
    } else {
        set_script_flag_bit(F_sbs35_pad02);
    }

    if ((get_script_flag_mask(F_sbs35_pad01) != 0) &&
        (get_script_flag_mask(F_sbs35_pad02) != 0)) {
        set_script_flag_bit(F_sbs35_pad03);
    } else {
        clear_script_flag_bit(F_sbs35_pad03);
    }

    clear_script_flag_bit(F_sbs35_pad12);
    clear_script_flag_bit(F_sbs35_pad13);
    clear_script_flag_bit(F_sbs35_pad14);
    clear_script_flag_bit(F_sbs35_pad15);
    set_script_flag_bit(F_sbs35_pad16);
}

/* Increments town_event_cycle_index and retains its low three bits, wrapping seven to zero. */
s32 advance_counter_modulo_eight(void)
{
    s32 index;

    index = (town_event_cycle_index + 1) & 7;
    town_event_cycle_index = index;
    return index;
}
