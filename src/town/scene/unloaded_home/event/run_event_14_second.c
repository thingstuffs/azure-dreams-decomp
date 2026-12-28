#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town.h"
#include "town/player/state.h"


/* Queries the sn_open_sekkyo_end script flag. */
s32 check_open_sekkyo_end_flag(struct SceneObjectSet *unused_0, s32 unused_1) {
    return get_script_flag_mask(sn_open_sekkyo_end);
}
