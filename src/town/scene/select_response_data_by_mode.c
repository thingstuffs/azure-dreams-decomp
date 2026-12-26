#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"
#include "town/data.h"


/* Select data by mode, initializing the data for mode 0. */
u8 *select_response_data_by_mode(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id) {
    u8 *data;

    if (person_id == TOWN_PERSON_WREATH) {
        return home_mode_four_response;
    }
    if (person_id == TOWN_PERSON_WEEDY) {
        return scene_mode_response_data;
    }
    if (person_id != 0) {
        data = home_default_event_response;
    } else {
        set_ending_event_state();
        data = home_ending_event_response;
    }
    return data;
}
