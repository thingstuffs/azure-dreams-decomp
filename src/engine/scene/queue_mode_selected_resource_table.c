#include "common.h"
#include "slus/runtime_directory.h"

#include "engine/scene.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"

/*
 * Queues the secondary resource table in SCENE_CATEGORY_DUNGEON and the primary table in other modes as
 * CD task 6.
 */
void queue_mode_selected_resource_table(void) {
    CdReadCommand *table = &primary_mode_resource_table;

    if (runtime_dispatch_mode_alias[0] == SCENE_CATEGORY_DUNGEON) {
        table = &secondary_mode_resource_table;
    }
    Control_CD(CdlReadN, table, NULL);
}
