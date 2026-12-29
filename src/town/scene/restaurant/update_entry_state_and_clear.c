#include "shared/town_root.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene/state_data.h"
#include "town/scene/entry_requests.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/scene/event.h"

/* Try the choice unless progress is 2 and reserve sequence 0x11 if no choice succeeds. Clear progress and the
 * dispatch code on success or fallback code 1. */
s32 apply_choice_or_reserve_sequence(SceneObjectSet *set, s32 entry_index)
{
    s32 update_result;
    u8 entry_state;

    update_result = 0;
    entry_state = town_scene_root->event_data[town_scene_root->entry_index].progress.state;
    scene_cell_dispatch_code = entry_state;
    if (entry_state != 2) {
        update_result = apply_choice_flag_if_unblocked(set, entry_index);
    }
    if ((update_result != 0) || (reserve_town_stream_11(), scene_cell_dispatch_code == 1)) {
        town_scene_root->event_data[town_scene_root->entry_index].progress.state = 0;
        scene_cell_dispatch_code = 0;
    }
    return update_result;
}
