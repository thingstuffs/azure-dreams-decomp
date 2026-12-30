#include "common.h"
#include "town/map/object_callback.h"
#include "town/event.h"
#include "town/map.h"

#include "town/map/replay_map_music.h"

/* Replay the town sequence if there is no active trigger runner or the first range entry fails to trigger. */
void retry_sound_sequence_when_ready(void) {
    if ((find_active_node_by_update_callback(run_map_triggers_or_retire) == NULL) ||
        (trigger_effect_when_in_range(map_active_callbacks) == 0)) {
        town_sd_sq_callagain();
    }
}
