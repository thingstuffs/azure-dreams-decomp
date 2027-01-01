/* Dispatch state callbacks by mode. */
#include "shared/town_person_ids.h"
#include "town/player/state/scripted_motion_and_deferred_actions.h"
#include "town/player.h"
#include "engine/script.h"

/* Runs town_player_action_callback; during a script, slot 1's motion ID picks a status callback, waits (0, 1) or is
 * cleared if negative. */
void dispatch_state_callback_by_mode(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                     s32 unused) {
    ObjectIndexSlot *slots;
    TownPlayerStateCallback callback;
    s8 status;

    if (is_runtime_script_or_map_change_pending() == 0) {
        town_player_action_callback(player, position, sprite);
        return;
    }
    slots = object_index_slots;
    status = slots[TOWN_PERSON_PLAYER].motion_id;
    if (status >= 2) {
        slot_status_callbacks[status](player, position, sprite);
        return;
    }
    if (status < 0) {
        callback = town_player_action_callback;
        slots[TOWN_PERSON_PLAYER].motion_id = 0;
        callback(player, position, sprite);
    }
}

/* Forward the four arguments to dispatch_state_callback_by_mode. */
void forward_state_callback_dispatch(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                     s32 unused) {
    dispatch_state_callback_by_mode(player, position, sprite, unused);
}
