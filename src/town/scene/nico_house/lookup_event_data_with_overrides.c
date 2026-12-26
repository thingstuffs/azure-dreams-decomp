#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/state_data.h"
#include "town/scene/event.h"
#include "town/scene/event_lookup_data.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/nico_house_scene_data.h"

/*
 * The two position entries carry packed addresses for their default data.
 *
 * Event 0x1c uses selector 1 and returns 0x8001a6bc.
 * Event 0x0b uses selector 0 and returns 0x8001a238.
 */
#include "town/data.h"

/*
 * The action dispatcher passes its selected 28-byte row as context to
 * both helpers. The Sero event advances the current status counter when
 * its flag lookup misses. Event 0x1c overrides the first visit.
 */
void *lookup_event_data_with_overrides(SceneObjectSet *set, s32 unused,
                                      s32 person_id)
{
    void *event_data;
    ScenePositionEntry *event_table;

    event_table = nico_house_event_position_entries;
    event_data = apply_entry_position(
        event_table,
        scene_event_lookup_context,
        set,
        person_id);
    if (person_id == TOWN_PERSON_NICO) {
        set_script_flag_bit(F_s34_sero_start);
        if (resolve_entry_flag(event_table, set, TOWN_PERSON_NICO) != 0) {
            return &nico_house_sero_repeat_response[0];
        }
        town_scene_root->event_data[town_scene_root->entry_index].progress.state++;
        if (town_scene_root->event_data[town_scene_root->entry_index].progress.state >= 5U) {
            set_script_flag_bit(F_s34_sero_quickstart);
        }
        return event_data;
    }
    if (person_id == TOWN_PERSON_NICOS_DAD) {
        if (get_script_flag_mask(F_sbs34_pad18) == 0) {
            set_script_flag_bit(F_sbs34_pad18);
            return nico_house_pad18_first_script;
        }
    }
    return event_data;
}
