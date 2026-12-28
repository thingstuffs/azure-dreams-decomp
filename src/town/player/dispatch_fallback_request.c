#include "common.h"

#include "engine/script.h"
#include "town/player/action_initializers.h"
#include "town/player.h"

/* Run the fallback handler when the request check returns zero. */
void dispatch_fallback_request(TownPlayerRecord *request, ObjectPosition *position, SpriteFrameState *sprite) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        start_player_standing(request, position, sprite);
    }
}
