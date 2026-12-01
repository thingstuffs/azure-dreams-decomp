#include "common.h"
#include "town/player.h"

/* Sets the output pointer to D_80090A6C. */
void set_no_op_scene_handler(s32 **out_ptr, struct ObjectPosition *unused_position, void *unused_context) {
    *out_ptr = no_op_scene_callback_b;
}
