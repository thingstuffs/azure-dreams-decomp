#include "town/scene/flags.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene/weapon_shop_scene_data.h"

/* Runs the shop follow-up check and returns the address of weapon_shop_second_followup_script. */
u8 *get_second_weapon_shop_followup_script(void) {
    func_800179A0();
    return weapon_shop_second_followup_script;
}
