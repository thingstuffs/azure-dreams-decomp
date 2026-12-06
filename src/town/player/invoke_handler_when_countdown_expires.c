#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/player/call_the_handler_selects_nonzero_entry_api.h"  /* extern */
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"                     /* extern */
#include "town/player/action_initializers.h"
#include "town/player/position.h"


/* Decrements the state countdown and invokes its handler when it expires. */
void invoke_handler_when_countdown_expires(TownPlayerRecord *state, ObjectPosition *update_ctx, SpriteFrameState *handler_ctx) {
    s16 countdown;

    resolve_collision_axis_order((update_ctx));
    if (state->timer == 0) {
        dispatch_selected_entry_if_nonzero(countdown_expiry_direction_frames, state, handler_ctx);
    }
    countdown = (u16) state->timer - 1;
    state->timer = countdown;
    if ((countdown << 0x10) <= 0) {
        init_actor_action_state(state, update_ctx, handler_ctx);
    }
}
