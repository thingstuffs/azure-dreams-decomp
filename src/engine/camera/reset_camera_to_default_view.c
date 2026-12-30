#include "engine/util/state_defaults.h"

#include "common.h"
s32 camera_default_rotation_xy = 0xFD80;
s32 camera_default_rotation_tail = 0x0;
s32 camera_default_origin_xy = 0x0;
s32 camera_default_origin_tail = 0x400;
#include "engine/camera.h"

/* Clears camera transition fields, restores the default origin and rotation, and binds the view reference. */
void reset_camera_to_default_view(void) {
    GameView *view = &g_game_work.view;

    bzero(&view->view_rotation_offset, 8);
    view->view_offset.words[0] = camera_default_origin_xy;
    view->view_offset.words[1] = camera_default_origin_tail;
    view->camera_rotation.words[0] = camera_default_rotation_xy;
    view->camera_rotation.words[1] = camera_default_rotation_tail;
    bzero(&view->camera_position, 8);
    view->slot[VIEW_SLOT_ROTATION].callback = NULL;
    view->slot[VIEW_SLOT_ROTATION_QUEUED].callback = NULL;
    view->slot[VIEW_SLOT_POSITION].callback = NULL;
    view->slot[VIEW_SLOT_POSITION_QUEUED].callback = NULL;
    bind_view_triplet_source(&view_reference_entity);
}
