#include "shared/game_work.h"
#include "shared/entity.h"
#include "engine/camera/position_work.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/util.h"

/* View slot callback: moves the camera position to that of the slot's position_source. */
void copy_camera_position_from_object(void *slot_work)
{
    ViewSlotWork *object = slot_work;
    ObjectPosition *source = object->position_source;

    g_game_work.view.camera_position.vx = source->x.w.i;
    g_game_work.view.camera_position.vy = source->y.w.i;
    g_game_work.view.camera_position.vz = source->z.w.i;
}

/* Registers the state pointer and the default callback copy_camera_position_from_object. */
void bind_view_triplet_source(void *source)
{
    game_view_state_alias.slot[0].work.tracking.position_source = source;
    game_view_state_alias.slot[0].callback = copy_camera_position_from_object;
}

/* Registers the state pointer and the default callback copy_view_source_position. */
void bind_camera_position_vector_source(struct Vec3s *source)
{
    game_view_state_alias.slot[0].work.tracking.vector = source;
    game_view_state_alias.slot[0].callback = copy_view_source_position;
}
