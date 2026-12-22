#include "engine/scene/cd_cohort_types.h"
#include "engine/cd_command_index.h"
#include "slus.h"
#include "slus/data.h"

/* Reset the global state fields and initialize the status bytes to 2 and 255. */
void reset_cd_command_retry_state(void) {
    cd_command_status_flags[0] = 2;
    cd_command_phase[0] = 0xFF;
    cd_driver_prefix[0].unk0 = 0;
    cd_command_read_index = 0;
    cd_command_write_index = 0;
    cd_driver_prefix[0].unk4 = 0;
    cd_driver_prefix[0].unk5 = 0;
    cd_verify_read_tail = 0;
    cd_event_payload = 0;
    cd_retry_counters_pending = 0;
    cd_driver_prefix[0].counter1 = 0;
    cd_driver_prefix[0].counter2 = 0;
}
