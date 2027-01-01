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

/* Adjusts a spell effect's draw depth relative to its stored origin and facing, advances animation, and
 * expires its timer. */
void update_timed_effect_depth_against_owner(TimedActorVisualEffectBody *body, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    DepthProjectionWork projection;
    s32 effect_depth;
    s32 reference_depth;
    s8 *depth_bias;
    ObjectPosition *reference_pos;

    projection.position.vx = position->x.w.i;
    projection.position.vy = position->y.w.i;
    projection.position.vz = position->z.w.i;
    effect_depth =
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag);

    reference_pos = body->reference_position;
    projection.position.vx = reference_pos->x.w.i;
    projection.position.vy = reference_pos->y.w.i;
    projection.position.vz = reference_pos->z.w.i;
    reference_depth =
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag);
    depth_bias = &view_direction_depth_biases[VIEW_DIRECTION(body->source_facing_angle)];
    sprite->depth_bias = effect_depth - reference_depth - *depth_bias * 2;

    advance_sprite_animation_and_textures(sprite);
    body->ticks_remaining--;
    if (body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
