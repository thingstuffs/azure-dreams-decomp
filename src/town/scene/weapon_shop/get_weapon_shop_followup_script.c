#include "town/scene/flags.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/scene/weapon_shop_scene_data.h"

/* Set the current object set's script flag and return weapon_shop_followup_script. */
u8 *get_weapon_shop_followup_script(void) {
    set_current_entry_script_flag();
    return weapon_shop_followup_script;
}
