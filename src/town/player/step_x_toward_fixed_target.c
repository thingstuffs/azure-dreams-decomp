#include "script_symbols.h"
#include "common.h"
#include "shared/entity.h"
#include "engine/object.h"
#include "town/player.h"

#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "shared/sprite_frame_state.h"

/* Move the record value toward 1218 by four and invoke completion handlers on arrival. */
void step_x_toward_fixed_target(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    if (position->x.w.i < 1218
            ? (position->x.w.i += 4) >= 1218
            : (position->x.w.i -= 4) <= 1218) {
        position->x.w.i = 1218;
        set_resident_bitmap_bit(sn_open_sekkyo_ready);
        stand_player_and_schedule_mode_dispatch(player, position, sprite);
    }
}
