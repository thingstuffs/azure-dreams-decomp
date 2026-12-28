#include "shared/town_person_ids.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/data.h"



/* Pick one of two global records by the selector. */
void *select_response_for_player_or_other(SceneObjectSet *unused_a, s32 unused_b, s32 person_id) {
    if (person_id == TOWN_PERSON_PLAYER) {
        return scene_mode_one_record;
    }
    return scene_event_buffer;
}
