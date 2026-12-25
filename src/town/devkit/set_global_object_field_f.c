#include "town/devkit.h"
#include "town/devkit/mode.h"

/* Sets the overlay mode in the devkit state block to 9. */
int set_overlay_mode_to_nine(void)
{
    return *(s32 *)&devkit_state_block_pointer->flag_bits[(u32)&devkit_state_overlay_work.mode] = 9;
}
