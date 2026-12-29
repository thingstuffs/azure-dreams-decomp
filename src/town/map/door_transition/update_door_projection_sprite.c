#include "common.h"
#include "shared/object_flags.h"
#include "town/menu/object.h"
#include "town/menu/motion.h"
#include "town/menu/state.h"
#include "sdk/libgte.h"
#include "engine/graphics/sprite_scratch.h"

/* Shade the door sprite from the parent's intensity and transform its coordinates with the selected matrix. Remove
 * it when the transition finishes. */
void update_door_projection_sprite(DoorProjectionChild *object, ObjectPosition *coords, SpriteFrameState *sprite) {
    s32 matrix_index;
    s32 red_scaled;
    s32 green_scaled;
    s32 blue_scaled;
    SpriteLinkedScratch *scratch;
    SVECTOR *position;
    MATRIX *matrix;
    DoorTransitionEffect *render_state;

    render_state = object->parent;
    scratch = LINKED_SPRITE_SCRATCH;
    if (render_state->finished != 0) {
        NODE_MARK_REMOVE(object);
        return;
    }
    object->update(object, coords, sprite);
    if ((object->color_flags & 0xFF) != 0) {
        sprite->color.c.r = render_state->intensity;
    } else {
        red_scaled = render_state->intensity * 3;
        sprite->color.c.r = red_scaled / 4;
    }
    if (((object->color_flags >> 8) & 0xFF) != 0) {
        sprite->color.c.g = render_state->intensity;
    } else {
        green_scaled = render_state->intensity * 3;
        sprite->color.c.g = green_scaled / 4;
    }
    if (((object->color_flags >> 16) & 0xFF) != 0) {
        sprite->color.c.b = render_state->intensity;
    } else {
        blue_scaled = render_state->intensity * 3;
        sprite->color.c.b = blue_scaled / 4;
    }
    scratch->work_vector.vx = object->x;
    scratch->work_vector.vy = object->y;
    scratch->work_vector.vz = object->z;
    matrix_index = object->use_second_matrix != 0;
    PushMatrix();
    matrix = &render_state->matrices[matrix_index];
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    position = &scratch->work_vector;
    RotTransSV(position, position, &scratch->gte_flag);
    PopMatrix();
    coords->x.w.i = scratch->work_vector.vx;
    coords->y.w.i = scratch->work_vector.vy;
    coords->z.w.i = scratch->work_vector.vz;
}
