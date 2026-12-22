#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/manoeva/action_sprite_effect.h"
#include "slus.h"
#include "dungeon/monster/manoeva.h"

/* Copy three object fields and set object and global flags from the processed status. */
void copy_linked_position_and_check_status(ActionSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.w.i = body->linked_position->x.w.i;
    position->y.w.i = body->linked_position->y.w.i;
    position->z.w.i = body->linked_position->z.w.i;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
