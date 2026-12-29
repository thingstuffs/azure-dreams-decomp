#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"
#include "town/data.h"


/* Return the home response for a speaker: Wreath and Weedy have their own, and person 0 also sets the ending state. */
u8 *select_home_response_by_person_or_ending(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id) {
    u8 *response;

    if (person_id == TOWN_PERSON_WREATH) {
        return home_mode_four_response;
    }
    if (person_id == TOWN_PERSON_WEEDY) {
        return scene_mode_response_data;
    }
    if (person_id != 0) {
        response = home_default_event_response;
    } else {
        set_ending_event_state();
        response = home_ending_event_response;
    }
    return response;
}
