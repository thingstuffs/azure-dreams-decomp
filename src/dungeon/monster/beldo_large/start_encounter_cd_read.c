#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/slus_cd_callback.h"
#include "shared/slus_callbacks.h"
#include "slus.h"
#include "dungeon/globals.h"
#include "engine/cd_commands.h"
#include "engine/scene/command_words.h"

/* Prepare the encounter resource, clear the ready flag and start a CD read. Queue a callback to set the flag on
 * completion. */
void start_encounter_cd_read(s32 resource_index) {
    CdReadCommand *descriptor;

    descriptor = prepare_encounter_resource_descriptor(resource_index);
    encounter_cd_ready = 0;
    Control_CD(CdlReadN, descriptor, NULL);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &encounter_cd_ready);
}
