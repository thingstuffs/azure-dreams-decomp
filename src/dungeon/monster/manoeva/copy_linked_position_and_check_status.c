#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/manoeva/action_sprite_effect.h"
#include "slus.h"
#include "dungeon/monster/manoeva.h"

   /* arg1 in copy_linked_position_and_check_status */

/* Copy three object fields and set object and global flags from the processed status. */
void copy_linked_position_and_check_status(ActionSpriteEffectBody *object, ObjectPosition *dest, SpriteFrameState *status) {
    dest->x.w.i = object->linked_position->x.w.i;
    dest->y.w.i = object->linked_position->y.w.i;
    dest->z.w.i = object->linked_position->z.w.i;
    advance_sprite_animation_and_textures(status);
    if (status->flags & 0x6000) {
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
