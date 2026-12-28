/* Resources of a map that are read only when the map has them. */
#include "common.h"
#include "engine/entity.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"
#include "slus/map_state.h"

/* Process a record with command six and finish the update. */
void submit_cd_command_six_and_drain(CdReadCommand *descriptor)
{
    Control_CD(CdlReadN, descriptor, 0);
    drain_cd_command_queue();
}

/* Publishes the selected descriptor and submits it as the payload of CD task six. */
void resource_load_current_optional_descriptor(void) {
    CdReadCommand *descriptor = map_runtime_state.next_descriptor;

    map_runtime_state.loaded_descriptor = descriptor;
    if (descriptor != 0) {
        submit_cd_command_six_and_drain(descriptor);
    }
}

/* Selects secondary_optional_resource_descriptor and starts loading the optional resource. */
void load_secondary_optional_resource_descriptor(void)
{
    map_runtime_state.next_descriptor = secondary_optional_resource_descriptor;
    resource_load_current_optional_descriptor();
}

/* Selects primary_optional_resource_descriptor and starts loading that optional resource descriptor. */
void load_primary_optional_resource_descriptor(void)
{
    map_runtime_state.next_descriptor = primary_optional_resource_descriptor;
    resource_load_current_optional_descriptor();
}
