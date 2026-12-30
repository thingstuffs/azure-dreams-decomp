#include "script_symbols.h"
#include "common.h"
#include "shared/game_state.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "dungeon/menu.h"
#include "dungeon/player/input.h"
#include "engine/runtime.h"
#include "dungeon/data.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "dungeon/player/camera_pitch_presets_data.h"
#include "slus/animation_tick_data.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/player.h"
#include "engine/camera.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "script_symbols.h"
/* Return 0 during camera lock, scripts, demos, playback, menus or pending activity. Otherwise read camera input and
 * return 1, skipping rotation and pitch while view slot 2 is busy. */
s32 update_dungeon_camera_from_pad(ActorRecord *body, ObjectPosition *unused_position,
    SpriteFrameState *unused_sprite, ActorRecord *unused_actor) {
    GameWork *game_work;
    short stopped;
    short camera_input_allowed;
    s32 changed;
    u16 preset_index;
    u16 log_flags;
    stopped = 0;
    camera_input_allowed = 0;
    changed = 0;
    game_work = &g_game_work;
    if (dungeon_floor_flags & FLOOR_CAMERA_LOCKED) {
        stopped = 1;
    }
    else {
        log_flags = GAME_STATE->log.head.flags;
        if (((log_flags & (LOG_SCRIPTED_SCENE | LOG_DEMO_FLOOR)) || (log_flags & LOG_PLAYBACK)) || (body->action_id == PLAYER_STATE_MENU)) {
            stopped = 1;
        }
        else
            if (has_pending_dungeon_activity(NULL) == 0) {
                camera_input_allowed = 1;
            }
            else {
                stopped = 1;
            }
    }
    if (stopped == 0) {
        if (g_game_work.view.slot[VIEW_SLOT_ROTATION].callback == NULL) {
            if ((game_work->controller.held & PAD_TRIANGLE) == 0) {
                if (game_work->controller.held & PAD_R1) {
                    changed = 1;
                    dungeon_camera_targets.rotation.z -= ANGLE_STEP;
                }
                else
                    if (game_work->controller.held & PAD_L1) {
                        changed = 1;
                        dungeon_camera_targets.rotation.z += ANGLE_STEP;
                    }
            }
            if (game_work->controller.held & PAD_TRIANGLE) {
                if (game_work->controller.pressed & PAD_L2) {
                    changed = 1;
                    preset_index = (GAME_STATE->camera_pitch_index + 1) & 3;
                    GAME_STATE->camera_pitch_index = preset_index;
                    dungeon_camera_targets.rotation.x = camera_pitch_presets[preset_index];
                }
            }
            if (changed != 0) {
                g_game_work.view.slot[VIEW_SLOT_ROTATION].callback = NULL;
                queue_view_slot(1);
                set_camera_targets(NULL, &dungeon_camera_targets.rotation, 1);
            }
        }
        if (game_work->controller.held & PAD_TRIANGLE) {
            if (game_work->controller.pressed & PAD_L1) {
                preset_index = (GAME_STATE->camera_depth_index + 1) & 3;
                GAME_STATE->camera_depth_index = preset_index;
                dungeon_floor_flags |= FLOOR_CAMERA_REFRESH;
                camera_depth_target[0] = camera_depth_presets[preset_index];
            }
        }
        if (game_work->controller.held & PAD_TRIANGLE) {
            if (game_work->controller.pressed & PAD_R2) {
                advance_wrapped_cycle_index();
            }
        }
        if (test_resident_bit(F_end_ending) != 0) {
            if (game_work->controller.pressed & PAD_SECOND(PAD_L1 | PAD_R1)) {
                animation_tick_scale = 1;
            }
            else
                if (game_work->controller.held & PAD_SECOND(PAD_L2 | PAD_R2)) {
                    animation_tick_scale = 2;
                }
        }
    }
    return camera_input_allowed;
}
