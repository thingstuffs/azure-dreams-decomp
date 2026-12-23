#include "engine/scene/cd_state.h"
#include "engine/runtime.h"
#include "sdk/libcd.h"
#include "slus.h"
#include "engine/cd_commands.h"

/*
 * cd_command_mode_byte is stored separately. CdControlB takes the address of that byte through
 * cd_command_phase[1] to preserve the placed address calculation.
 */

/* Tries CD mode 0x84 up to 16 times, increments retry counters on failure, then waits. */
void cd_set_mode_with_retry(void) {
    int attempts_left;

    cd_command_mode_byte = 0x84;
    for (attempts_left = 0x10; attempts_left != 0; attempts_left--) {
        if (CdControlB(CdlSetmode, &cd_command_phase[1], 0) != 0) {
            wait_512_vertical_syncs();
            return;
        }
    }
    cd_inc_retry_counters();
    wait_512_vertical_syncs();
}
