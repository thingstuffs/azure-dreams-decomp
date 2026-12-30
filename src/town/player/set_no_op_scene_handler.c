#include "common.h"
#include "town/player.h"

/* Installs noop_player_action. */
void set_noop_player_action(TownPlayerRecord *out_ptr, struct ObjectPosition *unused_position,
                            struct SpriteFrameState *sprite) {
    out_ptr->action_callback = noop_player_action;
}
