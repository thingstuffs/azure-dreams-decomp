#include "common.h"
#include "shared/game_work.h"
#include "engine/effect.h"
#include "shared/saved_view_vectors.h"

/* Update the four saved vectors and return 1 if any coordinate changed, otherwise return 0. */
s32 sync_saved_view_vectors(void)
{
    GameView *source;
    SavedViewVectors *saved;

    source = &g_game_work.view;
    saved = &saved_view_vectors;

    if (source->view_offset.parts.vx != saved->v[0].vx
        || source->view_offset.parts.vy != saved->v[0].vy
        || source->view_offset.parts.vz != saved->v[0].vz
        || source->view_rotation_offset.vx != saved->v[1].vx
        || source->view_rotation_offset.vy != saved->v[1].vy
        || source->view_rotation_offset.vz != saved->v[1].vz
        || source->camera_position.vx != saved->v[2].vx
        || source->camera_position.vy != saved->v[2].vy
        || source->camera_position.vz != saved->v[2].vz
        || source->camera_rotation.parts.camera_rotation_x != saved->v[3].vx
        || source->camera_rotation.parts.camera_rotation_y != saved->v[3].vy
        || source->camera_rotation.parts.viewAngle != saved->v[3].vz) {
        saved_view_vectors.v[0] = source->view_offset.parts;
        saved_view_vectors.v[1] = source->view_rotation_offset;
        saved_view_vectors.v[2] = source->camera_position;
        saved_view_vectors.v[3] = *(SVECTOR *)&source->camera_rotation.parts.camera_rotation_x;
        return 1;
    }
    return 0;
}
