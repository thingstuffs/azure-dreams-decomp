#include "common.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "engine/camera/interpolation.h"
#include "dungeon/data.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large/encounter_camera.h"

enum {
    BELDO_CAMERA_FOCUS_BELDO = 0,
    BELDO_CAMERA_REPEAT_FOCUS = 1,
    BELDO_CAMERA_RESTORE_ROTATION = 2,
    BELDO_CAMERA_PAN_TO_MIDPOINT = 4,
    BELDO_CAMERA_QUICK_MIDPOINT = 6,
    BELDO_CAMERA_ORBIT = 20,
    BELDO_CAMERA_ORBIT_DONE = 21
};

/*
 * Moves the encounter camera between Beldo and the player, selecting view angles by relative
 * octant and timed phases.
 */
void update_encounter_camera_focus(EncounterCameraBody *camera) {
    BeldoCameraYawSteps yaw_steps = beldo_camera_octant_yaw_steps;
    ObjectPosition *beldo_pos = beldo_actor_node->position;
    s16 base_octant;
    s16 octant;
    s32 state = camera->state;
    void *target_position;
    Vec3s *target_rotation;
    s32 transition_ticks;
    s32 y_sum_2;
    GameWork *globals_2;

    switch (state) {
    case BELDO_CAMERA_FOCUS_BELDO:
    {
        GameWork *globals;

        camera->timer = 0;
        camera->octant_offset = 2;
        camera->state++;
        beldo_camera_rotation.x = dungeon_camera_targets.rotation.x;
        beldo_camera_rotation.y = dungeon_camera_targets.rotation.y;
        beldo_camera_rotation.z = dungeon_camera_targets.rotation.z - 0x600;
        beldo_camera_position[0] = beldo_pos->x.w.i;
        beldo_camera_position[1] = beldo_pos->y.w.i - 0x100;
        beldo_camera_position[2] = beldo_pos->z.w.i;
        globals = &g_game_work;
        globals->view.slot[0].callback = globals->view.slot[2].callback = 0;
        queue_view_slot(1);
        queue_view_slot(0);
        set_camera_targets(beldo_camera_position, &beldo_camera_rotation, 0xA);
        return;
    }

    case BELDO_CAMERA_REPEAT_FOCUS:
        camera->timer++;
        if (camera->timer < 0x28) {
            return;
        } else {
            target_position = beldo_camera_position;
            target_rotation = &beldo_camera_rotation;
            transition_ticks = 0x14;
            camera->timer = 0; camera->state++;
            set_camera_targets(target_position, target_rotation, transition_ticks);
            return;
        }

    case BELDO_CAMERA_RESTORE_ROTATION:
        camera->timer++;
        if (camera->timer < 0x28) {
            return;
        }
        target_position = 0;
        target_rotation = &dungeon_camera_targets.rotation;
        transition_ticks = 0xA;

        camera->timer = 0; camera->state++;
        set_camera_targets(target_position, target_rotation, transition_ticks);
        return;

    case BELDO_CAMERA_PAN_TO_MIDPOINT:
    {
        s32 y_sum;
        GameWork *globals;

        camera->timer = 0;
        camera->state++;
        base_octant = get_player_relative_point_octant(beldo_pos);
        octant = base_octant + 3;
        beldo_camera_rotation.x = dungeon_camera_targets.rotation.x;
        beldo_camera_rotation.y = dungeon_camera_targets.rotation.y;
        if (octant >= DIRECTION_COUNT) {
            octant = base_octant - 5;
        }
        beldo_camera_rotation.z = yaw_steps.by_octant[octant] * 0x200;
        beldo_camera_position[0] = (beldo_pos->x.w.i + view_reference_entity.x.w.i) / 2;
        y_sum = beldo_pos->y.w.i + view_reference_entity.y.w.i;
        beldo_camera_position[1] = y_sum / 2;
        beldo_camera_position[2] = beldo_pos->z.w.i;
        globals = &g_game_work;
        globals->view.slot[0].callback = globals->view.slot[2].callback = 0;
        queue_view_slot(1);
        queue_view_slot(0);
        set_camera_targets(beldo_camera_position, &beldo_camera_rotation, 0xA);
        return;
    }

    case BELDO_CAMERA_QUICK_MIDPOINT:
    {
        s32 y_sum;
        GameWork *globals;

        camera->timer = 0;
        camera->state++;
        base_octant = get_player_relative_point_octant(beldo_pos);
        octant = base_octant + 2;
        beldo_camera_rotation.x = dungeon_camera_targets.rotation.x;
        beldo_camera_rotation.y = dungeon_camera_targets.rotation.y;
        if (octant >= DIRECTION_COUNT) {
            octant = base_octant - 6;
        }
        beldo_camera_rotation.z = yaw_steps.by_octant[octant] * 0x200;
        beldo_camera_position[0] = (beldo_pos->x.w.i + view_reference_entity.x.w.i) / 2;
        y_sum = beldo_pos->y.w.i + view_reference_entity.y.w.i;
        beldo_camera_position[1] = y_sum / 2;
        beldo_camera_position[2] = beldo_pos->z.w.i;
        globals = &g_game_work;
        globals->view.slot[0].callback = globals->view.slot[2].callback = 0;
        queue_view_slot(1);
        queue_view_slot(0);
        set_camera_targets(beldo_camera_position, &beldo_camera_rotation, 2);
        break;
    }

    case BELDO_CAMERA_ORBIT:
        if ((camera->timer & 0xF) == 0) {
            octant = get_player_relative_point_octant(beldo_pos);
            beldo_camera_rotation.x = dungeon_camera_targets.rotation.x;
            beldo_camera_rotation.y = dungeon_camera_targets.rotation.y;
            camera->octant_offset++;
            octant += camera->octant_offset;
            if (octant >= DIRECTION_COUNT) {
                octant -= DIRECTION_COUNT;
            }
            beldo_camera_rotation.z = yaw_steps.by_octant[octant] * 0x200;
            beldo_camera_position[0] = (beldo_pos->x.w.i + view_reference_entity.x.w.i) / 2;
            y_sum_2 = beldo_pos->y.w.i + view_reference_entity.y.w.i;
            beldo_camera_position[1] = y_sum_2 / 2;
            beldo_camera_position[2] = beldo_pos->z.w.i;
            globals_2 = &g_game_work;
            globals_2->view.slot[0].callback = globals_2->view.slot[2].callback = 0;
            queue_view_slot(1);
            queue_view_slot(0);
            set_camera_targets(beldo_camera_position, &beldo_camera_rotation, 4);
        }

        camera->timer++;
        if (camera->timer >= 0x79) {
            camera->timer = 0;
            camera->octant_offset = 0;
            camera->state++;
        }

    /* fallthrough */
    case BELDO_CAMERA_ORBIT_DONE:
    default:
        break;
    }
}
