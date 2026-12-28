#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/paired_scene_data.h"

#include "town/scene.h"

/* Returns a fixed response for the player, Weedy or Wreath; for anyone else uses select_first_or_later_use_value. */
void *select_data_for_requested_kind(s32 lookup_id, s32 lookup_index, s32 person_id) {
    if (person_id == TOWN_PERSON_PLAYER) {
        return paired_scene_shared_choice_response;
    }
    if (person_id == TOWN_PERSON_WEEDY) {
        return paired_scene_kind_five_response;
    }
    if (person_id == TOWN_PERSON_WREATH) {
        return paired_scene_kind_four_response;
    }
    return select_first_or_later_use_value(lookup_id, lookup_index, person_id);
}
