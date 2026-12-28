#include "shared/town_person_ids.h"
#include "town/scene/record_actions.h"
#include "town/scene/condition_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/scene/flags.h"


/* Return the response for the speaker; for the player also set Ftt_pad73, and for Guy the current entry's flag. */
void *select_person_response_and_update_flags(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    void *result;

    if (person_id == TOWN_PERSON_PLAYER) {
        set_script_flag_bit(Ftt_pad73);
        result = scene_event_buffer;
    } else if (person_id != TOWN_PERSON_GUY) {
        result = scene_other_action_response;
    } else {
        set_current_entry_script_flag();
        result = scene_guy_response;
    }
    return result;
}
