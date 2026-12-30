#include "town/devkit.h"
#include "town/devkit/mode.h"

/* Sets the overlay mode among the script's variables to 9. */
void set_overlay_mode_to_nine(void)
{
    *(s32 *)(devkit_flag_page_work.image_base + (s32)&script_overlay_mode) = 9;
}
