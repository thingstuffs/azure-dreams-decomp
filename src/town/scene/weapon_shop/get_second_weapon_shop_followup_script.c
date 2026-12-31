#include "town/scene/flags.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene/weapon_shop_scene_data.h"

/* Set the current object set's script flag and return weapon_shop_second_followup_script. */
u8 *get_second_weapon_shop_followup_script(void) {
    set_current_entry_script_flag();
    return weapon_shop_second_followup_script;
}
