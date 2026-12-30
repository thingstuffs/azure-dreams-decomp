#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"
#include "sdk/libgte.h"
#include "slus.h"

/* Turns a sprite effect by its angle as seen from the camera, raises it each update and removes it when its animation
 * ends. */
void update_sprite_angle_and_rise(RadialOffsetSpriteEffectBody *angle_source, ObjectPosition *position,
                                  SpriteFrameState *sprite) {
    sprite->angle_z =
        -((rcos(angle_source->angle - g_game_work.view.camera_rotation.parts.viewAngle) >> 4) << 8) >> 8;
    position->z.w.i -= 8;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(angle_source);
    }
}
