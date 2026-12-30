#include "common.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "engine/resource.h"
#include "sdk/libgte.h"

#include "engine/resource/camera_shake.h"

/* Build and install the combined rotation and translation from global transform state. */
void compose_and_install_camera_transform(void) {
    GameView *transform = &g_game_work.view;
    VECTOR rotated_pos;
    MATRIX view_offset_matrix;
    MATRIX combined_mat;
    MATRIX camera_matrix;
    MATRIX *camera_matrix_alias;
    SVECTOR neg_offset;
    s32 gte_flags;
    camera_matrix.t[2] = 0;
    camera_matrix.t[1] = 0;
    camera_matrix.t[0] = 0;
    view_offset_matrix.t[2] = 0;
    camera_matrix_alias = &camera_matrix;
    view_offset_matrix.t[0] = view_offset_matrix.t[1] = 0;
    RotMatrix(&transform->camera_rotation.parts.camera_rotation_x, &camera_matrix);
    SetRotMatrix(camera_matrix_alias);
    SetTransMatrix(&camera_matrix);
    neg_offset.vx = -transform->camera_position.vx;
    neg_offset.vy = -transform->camera_position.vy;
    neg_offset.vz = -transform->camera_position.vz;
    RotTrans(&neg_offset, &rotated_pos, &gte_flags);
    TransMatrix(&camera_matrix, &rotated_pos);
    RotMatrix(&transform->view_rotation_offset, &view_offset_matrix);
    SetRotMatrix(&view_offset_matrix);
    SetTransMatrix(&view_offset_matrix);
    RotTrans(&transform->view_offset.parts, &rotated_pos, &gte_flags);
    TransMatrix(&view_offset_matrix, &rotated_pos);
    apply_camera_shake(&view_offset_matrix);
    CompMatrix(&view_offset_matrix, &camera_matrix, &combined_mat);
    SetTransMatrix(&combined_mat);
    SetRotMatrix(&combined_mat);
}
