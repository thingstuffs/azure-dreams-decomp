#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"


/* Clears F_sbs10_pad22 and F_sbs10_pad30 in order. */
void clear_sbs10_pad22_and_pad30(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1) {
    clear_script_flag_bit(F_sbs10_pad22);
    clear_script_flag_bit(F_sbs10_pad30);
}
