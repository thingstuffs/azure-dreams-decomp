#include "town/devkit.h"
#include "town/devkit/mode.h"
#include "shared/town_building_ids.h"

/* Makes the arcade the building that the script goes on to build. */
void set_overlay_mode_to_nine(void) {
    *(s32 *)(devkit_flag_page_work.image_base + (s32)&script_building_id) = TOWN_BUILDING_ARCADE;
}
