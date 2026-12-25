#include "common.h"
#include "engine/cd.h"
#include "sdk/libgpu.h"
#include "town/scene/resource.h"
#include "town/scene/resource_request_data.h"
#include "dungeon/level/townmap.h"

/* Processes the selected catalog entry, stores its result, and updates the selection. */
void process_pending_resource_load(void)
{
    struct SpriteBundle **entry_result;

    if (town_resource_request != 0) {
        DrawSync(0);
        entry_result = load_cd_resource(town_request_resource_ids[town_resource_request - 1]);
        loaded_town_resource_attributes[0] = entry_result;
        if (town_resource_request == 1) {
            town_resource_request = 0;
            return;
        }
        town_resource_request = 1;
    }
}
