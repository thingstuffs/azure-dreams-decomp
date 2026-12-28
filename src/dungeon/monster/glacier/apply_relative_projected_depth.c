#include "engine/graphics/sprite_animation.h"
#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/glacier/projected_depth.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/glacier.h"
#include "sdk/libgte.h"




#include "modules/dungeon_ovl_7f43f800_p01.h"

/* Show and animate the effect, sorting it by its depth against its reference position and facing; mark it for removal
 * when the animation ends. */
void apply_relative_projected_depth(GlacierProjectedDepthBody *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR coords;
    s32 projection_flags;
    s32 depth_cue;
    s32 screen_xy[2];
    s16 depth_delta;
    s32 depth_bias;
    ObjectPosition *base_position;

    coords.vx = position->x.w.i;
    coords.vy = position->y.w.i;
    coords.vz = position->z.w.i;
    depth_delta = RotTransPers(&coords, screen_xy, &depth_cue, &projection_flags);
    base_position = entity->reference_position;
    coords.vx = base_position->x.w.i;
    coords.vy = base_position->y.w.i;
    coords.vz = base_position->z.w.i;
    depth_delta = depth_delta - RotTransPers(&coords, screen_xy, &depth_cue, &projection_flags);
    depth_bias = view_direction_depth_biases[VIEW_DIRECTION(entity->facing)] * 2;
    depth_delta += depth_bias;
    sprite->flags &= ~SPRITE_HIDDEN;
    sprite->depth_bias = depth_delta;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(entity);
    }
}
