#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "engine/node/registration.h"
#include "dungeon/actor/effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"

#include "dungeon/effect/screen.h"
#include "slus/data.h"

/* Creates four groups of 32 effect objects with angularly distributed motion. */
ObjectNodeHeader *create_four_groups_of_angular_effects(s16 pos_x, s16 pos_y, s16 pos_z, s32 unused) {
    GpuRectBuffer rect;
    s16 facing;
    s32 group_index;
    s32 sample_index;
    ObjectNodeHeader *effect;
    ObjectPosition *positions;
    AngularSegmentBody *effect_state;
    SpriteFrameState *sprite;

    rect.words[0] = RECT_WORD(896, 384);
    rect.words[1] = RECT_WORD(64, 64);
    facing = NEAREST_DIRECTION(view_facing_angle_alias + ANGLE_QUARTER_TURN) << DIRECTION_SHIFT;
    draw_textured_ellipse(&angular_effect_ellipse_source, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);

    for (group_index = 0; group_index < 4; group_index++) {
        for (sample_index = 0; sample_index < 32; sample_index++) {
            effect = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
            if (effect != NULL) {
                s32 sample_angle;

                effect->update_callback = update_effect_positions_and_fade;
                register_node(effect, draw_linked_segment_aligned_quads);

                positions = effect->position;
                positions->x.w.i = pos_x;
                positions->velocity_x.w.i = pos_x;
                positions->y.w.i = pos_y;
                positions->velocity_y.w.i = pos_y;
                positions->z.w.i = pos_z;
                positions->velocity_z.w.i = pos_z;

                sample_angle = sample_index << 7;
                effect_state = NODE_BODY(effect);
                effect_state->step_x = (rcos(facing + ANGLE_QUARTER_TURN) * rcos(sample_angle)) >> (5 - group_index);
                effect_state->step_y = (rsin(facing + ANGLE_QUARTER_TURN) * rcos(sample_angle)) >> (5 - group_index);
                effect_state->step_z = rsin(sample_angle) << ((group_index >> 1) + 7);

                sprite = effect->sprite;
                sprite->scale_x = sprite->scale_y = ONE / 4;
                sprite->color.word = COLOR_NEUTRAL;
                sprite->source = angular_effect_sprite_source;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                effect_state->fade_ticks = 12;
                effect_state->facing = facing;
            }
        }
    }
    return effect;
}
