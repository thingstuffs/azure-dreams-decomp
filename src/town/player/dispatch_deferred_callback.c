#include "common.h"
#include "engine/script.h"
#include "town/player.h"

/*
 * Invokes town_player_action_callback with the player, position and sprite only when
 * is_runtime_script_or_map_change_pending returns zero.
 */
void dispatch_deferred_callback(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 unused_value) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        void (*callback)(TownPlayerRecord *, ObjectPosition *, SpriteFrameState *) = town_player_action_callback;
                /* The callback is loaded into a local before the call, to match the original. */
        callback(player, position, sprite);
    }
}
