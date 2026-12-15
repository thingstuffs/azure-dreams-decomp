#include "common.h"
#include "m2c_compat.h"

#include "engine/window/model.h"
#include "engine/object.h"


/* Initialize a model relative to its parent, with unit scale and no rotation or translation. */
void init_unit_scale_record(WindowModel *state, WindowModel *parent) {
    state->unk_00 = 1;
    state->parent = parent;
    state->rotation_x = 0;
    state->rotation_y = 0;
    state->rotation_z = 0;
    state->offset_x = 0;
    state->offset_y = 0;
    state->offset_z = 0;
    state->scale_x = 0x1000;
    state->scale_y = 0x1000;
    state->scale_z = 0x1000;
    state->translation_x = 0;
    state->translation_y = 0;
    state->translation_z = 0;
    state->matrix.rotation_row0_xy = 0;
    state->matrix.rotation_row0_z_row1_x = 0;
    state->matrix.rotation_row1_yz = 0;
    state->matrix.rotation_row2_xy = 0;
    state->matrix.rotation_row2_z_pad = 0;
    state->matrix.translation_x = 0;
    state->matrix.translation_y = 0;
    state->matrix.translation_z = 0;
    state->ordering_depth = 0;
}
