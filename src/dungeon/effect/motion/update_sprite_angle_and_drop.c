#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"
#include "sdk/libgte.h"
#include "slus.h"

/* Update the derived angle and offset, then propagate status flags. */
void update_sprite_angle_and_drop(RadialOffsetSpriteEffectBody *angle_source, ObjectPosition *position, SpriteFrameState *angle_state)
{
    angle_state->angle_z =
        (s16)((s32)(-((rcos(angle_source->angle - g_game_work.view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8);
    position->z.w.i -= 8;
    advance_sprite_animation_and_textures(angle_state);
    if (angle_state->flags & 0x6000) {
        NODE_HEADER(angle_source)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
