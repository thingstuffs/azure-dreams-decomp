#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene/paired_scene_data.h"

#include "sdk/libgte_matrix.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_state.h"

// Selects a data pointer by kind, using the current index for table entries.
#include "modules/town_ovl_3ef1c8.h"
#include "shared/town_person_ids.h"

void *select_choice_data_by_kind(s32 unused0, s32 unused1, s32 person_id) {
    if (person_id == TOWN_PERSON_WEEDY) {
        return paired_scene_kind_five_response;
    }
    if (person_id == TOWN_PERSON_WREATH) {
        return paired_scene_kind_four_response;
    }
    if (person_id == TOWN_PERSON_PLAYER) {
        return choice_kind_one_response_pointers[scene_choice_index];
    }
    return choice_response_pointers[scene_choice_index];
}
