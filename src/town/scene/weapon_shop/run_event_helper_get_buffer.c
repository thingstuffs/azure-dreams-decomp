#include "town/scene/flags.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/scene/weapon_shop_scene_data.h"

/* Runs the shop follow-up check and returns the address of weapon_shop_followup_script. */
u8 *run_event_helper_get_buffer(void) {
    func_800179A0();
    return weapon_shop_followup_script;
}
