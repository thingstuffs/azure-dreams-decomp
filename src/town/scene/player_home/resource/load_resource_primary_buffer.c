#include "script_symbols.h"
#include "common.h"
#include "town/scene/resource.h"
#include "town/player/state.h"
#include "town/scene/sbs01_scene_data.h"

/* Sets F_sbs01_pad11 and returns the address of sbs01_pad11_first_script. */
u8 *set_pad11_and_return_first_script(void) {
    set_script_flag_bit(F_sbs01_pad11);
    return sbs01_pad11_first_script;
}
