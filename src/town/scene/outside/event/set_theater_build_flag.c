#include "town/player.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"

/* Set flag F_engei_build. */
void set_script_flag_engei_build(void) {
    set_script_flag_bit(F_engei_build);
}
