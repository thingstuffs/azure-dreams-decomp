#include "common.h"
#include "m2c_compat.h"

#include "records/Rec_D_80081FDC.h"
#include "engine/object.h"


/* Initialize a model relative to its parent, with unit scale and no rotation or translation. */
void init_unit_scale_record(Rec_D_80081FDC *state, Rec_D_80081FDC *parent) {
    state->unk_00 = 1;
    state->parent = parent;
    state->rotation_x = 0;
    state->unk_0A = 0;
    state->unk_0C = 0;
    state->unk_10 = 0;
    state->unk_14 = 0;
    state->unk_18 = 0;
    state->unk_20 = 0x1000;
    state->unk_24 = 0x1000;
    state->unk_28 = 0x1000;
    state->unk_30 = 0;
    state->unk_34 = 0;
    state->unk_38 = 0;
    state->matrix.rotation_row0_xy = 0;
    state->matrix.rotation_row0_z_row1_x = 0;
    state->matrix.rotation_row1_yz = 0;
    state->matrix.rotation_row2_xy = 0;
    state->matrix.rotation_row2_z_pad = 0;
    state->matrix.translation_x = 0;
    state->matrix.translation_y = 0;
    state->matrix.translation_z = 0;
    state->unk_60 = 0;
}
