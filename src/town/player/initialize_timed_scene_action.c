#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_object.h"
#include "slus.h"
#include "town/player.h"
#include "town/data.h"

#include "shared/sprite_frame_state.h"
#include "town/player/position_handlers.h"

/* Initialize the record with its handler and a count of twelve. */
void initialize_timed_scene_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(0x510);
    dispatch_selected_entry_if_nonzero(timed_scene_handler_entries, player, sprite);
    player->action_callback = &D_80091AF0;
    player->timer = 0xC;
}
