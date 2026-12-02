#include "common.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "shared/game_work.h"
#include "engine/camera.h"

typedef struct {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 pad6[2];
} S_80174CF0;

extern S_80174CF0 ghosh_camera_rotation_target;

/* Initializes the destination state from the source and submits it for processing. */
void reapply_dungeon_camera_targets(void)
{
    S_80174CF0 *destinationState = &ghosh_camera_rotation_target;

    destinationState->unk4 = 0;
    g_game_work.view.slot[2].callback = 0;
    ghosh_camera_rotation_target.unk0 = dungeon_camera_targets.rotation.x;
    destinationState->unk2 = dungeon_camera_targets.rotation.y;
    queue_view_slot(1);
    set_camera_targets(0, destinationState, 10);
}
