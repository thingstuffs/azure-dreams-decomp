#include "town/player/state.h"
#include "town/scene/event/counter_callback.h"
#include "script_symbols.h"
#include "shared/town_root.h"
#include "shared/town_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/data.h"


extern void clear_thirty_six_table_fields(void);

/* Installs the town callback, enforces a minimum town value of 40, and runs the setup sequence. */
void init_town_event_counter(void)
{
    s32 current_town_value;
    TownStateRecord *town = town_scene_root->town_state;

    current_town_value = town->unk_35BE;
    scene_counter_clear_callback = clear_thirty_six_table_fields;
    if (current_town_value < 40) {
        town->unk_35BE = 40;
    }
    clear_script_flag_bit(F_sbs42_pad11);
    clear_script_flag_bit(F_sbs42_pad12);
    town_event_counter = 0;
    clear_script_flag_bit(F_sbs42_pad14);
}
