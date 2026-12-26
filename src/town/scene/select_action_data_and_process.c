#include "shared/town_person_ids.h"
#include "town/scene/record_actions.h"
#include "town/scene/condition_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/scene/flags.h"


/* Dispatch the selected action and return its associated data pointer. */
void *select_action_data_and_process(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    void *result;

    if (person_id == TOWN_PERSON_PLAYER) {
        set_script_flag_bit(Ftt_pad73);
        result = scene_event_buffer;
    } else if (person_id != TOWN_PERSON_GUY) {
        result = scene_other_action_response;
    } else {
        set_current_entry_script_flag();
        result = scene_action_three_response;
    }
    return result;
}
