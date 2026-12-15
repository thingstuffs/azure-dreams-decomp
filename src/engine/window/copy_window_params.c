#include "engine/window/params.h"

/* Apply the transform, copy both layers and reset their live texture offsets. */
void copy_window_params(DRAW_DESC *draw, const WindowParameters *source) {
    draw->render.model->ordering_depth = source->ordering_depth;
    draw->render.model->offset_x = source->offset_x;
    draw->render.model->offset_y = source->offset_y;
    draw->render.model->offset_z = source->offset_z;
    draw->render.model->translation_x = source->translation_x;
    draw->render.model->translation_y = source->translation_y;
    draw->render.model->translation_z = source->translation_z;
    draw->render.model->rotation_x = source->rotation_x;
    draw->render.model->rotation_y = source->rotation_y;
    draw->render.model->rotation_z = source->rotation_z;

    draw->textured.origin = source->textured.origin;
    draw->textured.size = source->textured.size;
    draw->textured.page = source->textured.page;
    draw->textured.texture_size = source->textured.texture_size;
    draw->textured.color = source->textured.color;
    draw->textured.clut_x = source->textured.clut_x;
    draw->textured.clut_y = source->textured.clut_y;
    draw->textured.tex_y = 0;
    draw->textured.tex_x = 0;

    draw->solid.origin = source->solid.origin;
    draw->solid.size = source->solid.size;
    draw->solid.page = source->solid.page;
    draw->solid.texture_size = source->solid.texture_size;
    draw->solid.color = source->solid.color;
    draw->solid.clut_x = source->solid.clut_x;
    draw->solid.clut_y = source->solid.clut_y;
    draw->solid.tex_y = 0;
    draw->solid.tex_x = 0;
}
