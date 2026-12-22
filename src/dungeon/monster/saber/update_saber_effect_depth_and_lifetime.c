#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "slus.h"
#include "sdk/libgte.h"
#include "dungeon/monster/saber.h"
#include "shared/object_node.h"
#include "dungeon/effect/depth_projection_work.h"
#include "slus/data.h"
#include "shared/object_flags.h"

#include "shared/view_direction_depth_data.h"

/* Adjusts a Saber effect's draw depth relative to its stored origin and facing, advances animation, and
 * expires its timer. */
void update_saber_effect_depth_and_lifetime(SelectedItemActionEffectBody *body, MovingPosition *position, SpriteFrameState *sprite)
{
    DepthProjectionWork work;
    s32 position_value;
    s32 reference_value;
    s8 *angle_bias;
    ObjectPosition *reference_pos;

    work.position.vx = position->x;
    work.position.vy = position->y;
    work.position.vz = position->z;
    position_value = RotTransPers(&work.position, &work.screen_xy, &work.depth_cue, &work.gte_flag);

    reference_pos = body->reference_position;
    work.position.vx = reference_pos->x.w.i;
    work.position.vy = reference_pos->y.w.i;
    work.position.vz = reference_pos->z.w.i;
    reference_value = RotTransPers(&work.position, &work.screen_xy, &work.depth_cue, &work.gte_flag);
    angle_bias = &view_direction_depth_biases[
        VIEW_DIRECTION(body->facing)];
    sprite->depth_bias = position_value - reference_value - *angle_bias * 2;

    advance_sprite_animation_and_textures(sprite);
    body->ticks_remaining--;
    if ((s16)body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
