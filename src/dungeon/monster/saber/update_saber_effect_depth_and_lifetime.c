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

   /* the 0x2 bytes before arg0 in update_saber_effect_depth_and_lifetime, addressed as arg0[-1] */


#include "shared/view_direction_depth_data.h"

/* Adjusts a Saber effect's draw depth relative to its stored origin and facing, advances animation, and
 * expires its timer. */
void update_saber_effect_depth_and_lifetime(SelectedItemActionEffectBody *state, MovingPosition *position, SpriteFrameState *sprite)
{
    DepthProjectionWork work;
    s16 ticks_left;
    s32 position_value;
    s32 reference_value;
    s8 *angle_bias;
    ObjectPosition *reference_pos;

    work.position.vx = position->x;
    work.position.vy = position->y;
    work.position.vz = position->z;
    position_value = RotTransPers(&work.position, &work.screen_xy, &work.depth_cue, &work.gte_flag);

    reference_pos = state->reference_position;
    work.position.vx = reference_pos->x.w.i;
    work.position.vy = reference_pos->y.w.i;
    work.position.vz = reference_pos->z.w.i;
    reference_value = RotTransPers(&work.position, &work.screen_xy, &work.depth_cue, &work.gte_flag);
    angle_bias = &view_direction_depth_biases[
        VIEW_DIRECTION(state->facing)];
    sprite->depth_bias = position_value - reference_value - *angle_bias * 2;

    advance_sprite_animation_and_textures(sprite);
    ticks_left = state->ticks_remaining - 1;
    state->ticks_remaining = ticks_left;
    if ((ticks_left << 16) <= 0) {
        NODE_MARK_REMOVE(state);
    }
}
