#include "shared/game_work.h"
#include "shared/entity.h"
#include "engine/camera/position_work.h"

/* The callback receives slot +4. The position pointer is at slot +0x24. */
void copy_camera_position_from_object(void *slot_work)
{
    CameraPositionWork *object = slot_work;
    ObjectPosition *source = object->position_source;

    g_game_work.view.camera_position.camera_position_x = source->x.w.i;
    g_game_work.view.camera_position.camera_position_y = source->y.w.i;
    g_game_work.view.camera_position.camera_position_z = source->z.w.i;
}
