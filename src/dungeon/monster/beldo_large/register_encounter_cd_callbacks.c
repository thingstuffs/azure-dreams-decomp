#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/slus_cd_callback.h"
#include "shared/slus_callbacks.h"
#include "slus.h"
#include "dungeon/globals.h"
#include "engine/cd_commands.h"

/* Clears the status flag and registers the callback and status handlers. */
void register_encounter_cd_callbacks(s32 input_value) {
    void *callback;

    callback = prepare_encounter_resource_descriptor(input_value);
    encounter_cd_ready = 0;
    Control_CD(CdlReadN, callback, 0);
    Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &encounter_cd_ready);
}
