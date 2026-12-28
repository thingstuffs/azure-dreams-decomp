#include "engine/window/params.h"

/* Apply the transform, copy both layers and reset their live texture offsets. */
void copy_window_params(DRAW_DESC *draw, const WindowParameters *source) {
    draw->render.model->ordering_depth = source->ordering_depth;
    draw->render.model->offset.vx = source->offset_x;
    draw->render.model->offset.vy = source->offset_y;
    draw->render.model->offset.vz = source->offset_z;
    draw->render.model->translation.vx = source->translation_x;
    draw->render.model->translation.vy = source->translation_y;
    draw->render.model->translation.vz = source->translation_z;
    draw->render.model->rotation.vx = source->rotation_x;
    draw->render.model->rotation.vy = source->rotation_y;
    draw->render.model->rotation.vz = source->rotation_z;

    draw->textured.origin = source->textured.origin;
    draw->textured.size = source->textured.size;
    draw->textured.page = source->textured.page;
    draw->textured.texture_size = source->textured.texture_size;
    draw->textured.color = source->textured.color;
    draw->textured.clut_x = source->textured.clut_x;
    draw->textured.clut_y = source->textured.clut_y;
    draw->textured.tex_x = draw->textured.tex_y = 0;

    draw->gradient.origin = source->gradient.origin;
    draw->gradient.size = source->gradient.size;
    draw->gradient.page = source->gradient.page;
    draw->gradient.texture_size = source->gradient.texture_size;
    draw->gradient.color = source->gradient.color;
    draw->gradient.clut_x = source->gradient.clut_x;
    draw->gradient.clut_y = source->gradient.clut_y;
    draw->gradient.tex_x = draw->gradient.tex_y = 0;
}
