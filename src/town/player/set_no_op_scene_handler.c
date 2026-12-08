#include "common.h"
#include "town/player.h"

/* Installs no_op_scene_callback_b. */
void set_no_op_scene_handler(TownPlayerRecord *out_ptr, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    out_ptr->action_callback = no_op_scene_callback_b;
}
