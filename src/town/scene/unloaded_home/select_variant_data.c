#include "shared/town_person_ids.h"
#include "town/scene/choice_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/paired_scene_data.h"

#include "shared/object_node.h"

/* Return the shared choice response for the player and the default response for anyone else. */
void *select_default_or_player_choice_response(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    if (person_id != TOWN_PERSON_PLAYER) {
        return variant_default_response;
    }
    return paired_scene_shared_choice_response;
}
