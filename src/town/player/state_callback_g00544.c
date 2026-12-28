/* Dispatch state callbacks by mode. */
#include "town/player/state_callback_g00544.h"
#include "town/player.h"
#include "engine/script.h"

/* Dispatches the player action or indexed callback according to script activity and the signed mode. */
void dispatch_state_callback_by_mode(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, s32 unused) {
    ObjectIndexSlot *state;
    TownPlayerStateCallback callback;
    s8 status;

    if (is_runtime_script_or_map_change_pending() == 0) {
        town_player_action_callback(player, position, sprite);
        return;
    }
    state = object_index_slots;
    status = state[1].motion_id;
    if (status >= 2) {
        slot_status_callbacks[status](player, position, sprite);
        return;
    }
    if (status < 0) {
        callback = town_player_action_callback;
        state[1].motion_id = 0;
        callback(player, position, sprite);
    }
}

/* Forward the value, context, data, and mode to dispatch_state_callback_by_mode. */
void forward_state_callback_dispatch(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, s32 mode) {
    dispatch_state_callback_by_mode(player, position, sprite, mode);
}
