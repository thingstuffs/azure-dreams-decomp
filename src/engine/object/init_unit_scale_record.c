#include "common.h"

#include "engine/window/model.h"
#include "engine/object.h"


/* Initialize a model relative to its parent, with unit scale and no rotation or translation. */
void init_unit_scale_record(WindowModel *model, WindowModel *parent) {
    model->in_use = 1;
    model->parent = parent;
    model->rotation_x = 0;
    model->rotation_y = 0;
    model->rotation_z = 0;
    model->offset_x = 0;
    model->offset_y = 0;
    model->offset_z = 0;
    model->scale_x = ONE;
    model->scale_y = ONE;
    model->scale_z = ONE;
    model->translation_x = 0;
    model->translation_y = 0;
    model->translation_z = 0;
    model->matrix.words.rotation_row0_xy = 0;
    model->matrix.words.rotation_row0_z_row1_x = 0;
    model->matrix.words.rotation_row1_yz = 0;
    model->matrix.words.rotation_row2_xy = 0;
    model->matrix.words.rotation_row2_z_pad = 0;
    model->matrix.words.translation_x = 0;
    model->matrix.words.translation_y = 0;
    model->matrix.words.translation_z = 0;
    model->ordering_depth = 0;
}
