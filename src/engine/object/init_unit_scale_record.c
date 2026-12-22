#include "common.h"

#include "engine/window/model.h"
#include "engine/object.h"


/* Initialize a model relative to its parent, with unit scale and no rotation or translation. */
void init_unit_scale_record(WindowModel *model, WindowModel *parent) {
    model->unk_00 = 1;
    model->parent = parent;
    model->rotation_x = 0;
    model->rotation_y = 0;
    model->rotation_z = 0;
    model->offset_x = 0;
    model->offset_y = 0;
    model->offset_z = 0;
    model->scale_x = 0x1000;
    model->scale_y = 0x1000;
    model->scale_z = 0x1000;
    model->translation_x = 0;
    model->translation_y = 0;
    model->translation_z = 0;
    model->matrix.rotation_row0_xy = 0;
    model->matrix.rotation_row0_z_row1_x = 0;
    model->matrix.rotation_row1_yz = 0;
    model->matrix.rotation_row2_xy = 0;
    model->matrix.rotation_row2_z_pad = 0;
    model->matrix.translation_x = 0;
    model->matrix.translation_y = 0;
    model->matrix.translation_z = 0;
    model->ordering_depth = 0;
}
