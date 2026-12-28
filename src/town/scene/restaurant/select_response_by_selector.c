#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/record_queries.h"
#include "town/scene/restaurant_mode_responses.h"
#include "town/scene.h"





/* Returns the reply for Coppe, Dar, Bet or Hunter 52, the alternate one while the scene anchor's Z is -48 or -56; 0
 * for others. */
s32 *select_restaurant_response_by_person_and_z(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id) {
    s32 *result;

    result = NULL;
    if (person_id == TOWN_PERSON_COPPE) {
        if (get_scene_anchor_z() == -0x30 || get_scene_anchor_z() == -0x38) {
            result = &town_selector_27_alternate_response;
        } else {
            result = &town_selector_27_default_response;
        }
    } else if (person_id == TOWN_PERSON_DAR) {
        if (get_scene_anchor_z() == -0x30 || get_scene_anchor_z() == -0x38) {
            result = &town_selector_44_alternate_response;
        } else {
            result = &town_selector_44_default_response;
        }
    } else if (person_id == TOWN_PERSON_BET) {
        if (get_scene_anchor_z() == -0x30 || get_scene_anchor_z() == -0x38) {
            result = &town_selector_49_alternate_response;
        } else {
            result = &town_selector_49_default_response;
        }
    } else if (person_id == TOWN_PERSON_HUNTER_52) {
        if (get_scene_anchor_z() == -0x30 || get_scene_anchor_z() == -0x38) {
            result = &town_selector_52_alternate_response;
        } else {
            result = &town_selector_52_default_response;
        }
    }
    return result;
}
