#include "town/scene/map_entry_responses.h"
#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

extern s32 scene_dispatch_started;

// Dispatches a value and code with state-selected data, setting the state for codes other than 0x2D.
void select_response_by_start_state(TownObjectSet *value, s32 unused, s32 code) {
    void *selectedData;

    if (scene_dispatch_started != 0) {
        selectedData = D_8001B944;
    } else {
        selectedData = D_8001B924;
    }
    if (code != 0x2D) {
        scene_dispatch_started = 1;
    }
    apply_entry_position(selectedData, scene_dispatch_context, value, code);
}
