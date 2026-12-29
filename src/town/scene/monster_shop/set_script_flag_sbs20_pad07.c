#include "script_symbols.h"
#include "town/player/state.h"
#include "common.h"
#include "town/scene.h"

/* Sets the script flag sbs20_pad07. The image holds this code twice; the copy that bind_shop_object_set_and_clear_pad07
 * calls, clear_script_flag_sbs20_pad07, reaches clear_script_flag_bit instead. */
void set_script_flag_sbs20_pad07(void) {
    func_8001849C(F_sbs20_pad07);
}
