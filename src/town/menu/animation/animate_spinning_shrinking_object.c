#include "common.h"
#include "engine/graphics/sprite_scratch.h"
#include "town/menu/motion.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "town/menu.h"
#include "town/menu/animation.h"
#include "shared/direction.h"

/* Spin and shrink the object, update both transforms, and mark completion at zero extent. */
s32 animate_spinning_shrinking_object(struct DoorTransitionEffect *effect, const struct ObjectPosition *position,
                                      struct SpriteFrameState *unused_sprite) {
    s32 next_timer;
    SpriteLinkedScratch *scratch = LINKED_SPRITE_SCRATCH;
    VECTOR *translation;
    SVECTOR *rotation;
    VECTOR *scale;
    MATRIX *first_matrix;
    MATRIX *second_matrix;
    s32 animation_time;
    s32 wave_value;

    effect->angle_y += 0x16;

    next_timer = effect->intensity_phase + 5;
    effect->intensity_phase = next_timer;
    effect->intensity += 5;
    if (next_timer >= 255)
        effect->intensity_phase = 255;

    animation_time = effect->intensity_phase;
    if (animation_time < 0xC1)
        wave_value = rsin(animation_time * 5);
    else
        wave_value = rsin((animation_time * 0x10) - ANGLE_QUARTER_TURN);
    if (wave_value < 0) {
        wave_value += 0xF;
        effect->intensity = wave_value >> 4;
    } else {
        effect->intensity = wave_value >> 4;
    }
    if (effect->intensity >= COLOR_CHANNEL_MAX)
        effect->intensity = COLOR_CHANNEL_MAX;

    effect->spin_scale -= 6;
    if (effect->spin_scale < 0)
        effect->spin_scale = 0;

    translation = &scratch->translation;
    PushMatrix();
    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i - (effect->half_height / 2);
    scratch->scale.vx = effect->spin_scale;
    scratch->scale.vy = effect->spin_scale;
    scratch->scale.vz = effect->spin_scale;

    scratch->work_vector.vx = effect->angle_x;
    scratch->work_vector.vy = effect->angle_y;
    scratch->work_vector.vz = effect->angle_z;
    first_matrix = &effect->matrices[0];
    TransMatrix(first_matrix, translation);

    rotation = &scratch->work_vector;
    RotMatrix(rotation, first_matrix);
    scale = &scratch->scale;
    ScaleMatrix(first_matrix, scale);

    scratch->work_vector.vx = -effect->angle_x;
    scratch->work_vector.vy = -effect->angle_y;
    scratch->work_vector.vz = -effect->angle_z;
    second_matrix = &effect->matrices[1];
    TransMatrix(second_matrix, translation);
    RotMatrix(rotation, second_matrix);
    ScaleMatrix(second_matrix, scale);
    PopMatrix();
    draw_random_tinted_triangle_outlines(effect);

    if (effect->spin_scale == 0) {
        effect->finished = 1;
        return 1;
    }
    return 0;
}
