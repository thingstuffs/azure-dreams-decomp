#include "common.h"
#include "shared/game_work.h"
#include "engine/effect.h"
#include "shared/saved_view_vectors.h"

/* Update the four saved vectors and return 1 if any coordinate changed, otherwise return 0. */
s32 sync_saved_view_vectors(void) {
    GameView *source;
    SavedViewVectors *saved;

    source = &g_game_work.view;
    saved = &saved_view_vectors;

    if (source->view_offset.parts.vx != saved->view_offset.vx ||
        source->view_offset.parts.vy != saved->view_offset.vy ||
        source->view_offset.parts.vz != saved->view_offset.vz ||
        source->view_rotation_offset.vx != saved->view_rotation_offset.vx ||
        source->view_rotation_offset.vy != saved->view_rotation_offset.vy ||
        source->view_rotation_offset.vz != saved->view_rotation_offset.vz ||
        source->camera_position.vx != saved->camera_position.vx ||
        source->camera_position.vy != saved->camera_position.vy ||
        source->camera_position.vz != saved->camera_position.vz ||
        source->camera_rotation.parts.camera_rotation_x != saved->camera_rotation.vx ||
        source->camera_rotation.parts.camera_rotation_y != saved->camera_rotation.vy ||
        source->camera_rotation.parts.viewAngle != saved->camera_rotation.vz) {
        saved_view_vectors.view_offset = source->view_offset.parts;
        saved_view_vectors.view_rotation_offset = source->view_rotation_offset;
        saved_view_vectors.camera_position = source->camera_position;
        saved_view_vectors.camera_rotation = source->camera_rotation.vector;
        return 1;
    }
    return 0;
}
