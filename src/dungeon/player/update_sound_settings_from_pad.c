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
/* Apply the pad's camera controls unless the camera is locked, a script or menu runs or the game is busy; return 1
 * when they were read. */
s32 update_dungeon_camera_from_pad(ActorRecord *actor, ObjectPosition *unused_motion,
    SpriteFrameState *unused_sprite, ActorRecord *unused_actor)
{
    GameWork *base;
    short stopped;
    short result;
    s32 changed;
    u16 value;
    u16 input_flags;
    stopped = 0;
    result = 0;
    changed = 0;
    base = &g_game_work;
    if (dungeon_floor_flags & FLOOR_CAMERA_LOCKED) {
        stopped = 1;
    }
    else {
        input_flags = GAME_STATE->log.head.flags;
        if (((input_flags & (LOG_SCRIPTED_SCENE | LOG_DEMO_FLOOR)) || (input_flags & LOG_PLAYBACK)) || (actor->action_id == PLAYER_STATE_MENU)) {
            stopped = 1;
        }
        else
            if (has_pending_dungeon_activity(0) == 0) {
                result = 1;
            }
            else {
                stopped = 1;
            }
    }
    if (stopped == 0) {
        if (g_game_work.view.slot[2].callback == 0) {
            if ((base->buttons & PAD_TRIANGLE) == 0) {
                if (base->buttons & PAD_R1) {
                    changed = 1;
                    dungeon_camera_targets.rotation.z -= 0x200;
                }
                else
                    if (base->buttons & PAD_L1) {
                        changed = 1;
                        dungeon_camera_targets.rotation.z += 0x200;
                    }
            }
            if (base->buttons & PAD_TRIANGLE) {
                if (base->pressed_buttons & PAD_L2) {
                    changed = 1;
                    value = (GAME_STATE->camera_pitch_index + 1) & 3;
                    GAME_STATE->camera_pitch_index = value;
                    dungeon_camera_targets.rotation.x = camera_pitch_presets[value];
                }
            }
            if (changed != 0) {
                g_game_work.view.slot[2].callback = 0;
                queue_view_slot(1);
                set_camera_targets(0, &dungeon_camera_targets.rotation, 1);
            }
        }
        if (base->buttons & PAD_TRIANGLE) {
            if (base->pressed_buttons & PAD_L1) {
                value = (GAME_STATE->camera_depth_index + 1) & 3;
                GAME_STATE->camera_depth_index = value;
                dungeon_floor_flags |= FLOOR_CAMERA_REFRESH;
                camera_depth_target[0] = camera_depth_presets[value];
            }
        }
        if (base->buttons & PAD_TRIANGLE) {
            if (base->pressed_buttons & PAD_R2) {
                advance_wrapped_cycle_index();
            }
        }
        if (test_resident_bit(F_end_ending) != 0) {
            if (base->pressed_buttons & PAD_SECOND(PAD_L1 | PAD_R1)) {
                animation_tick_scale = 1;
            }
            else
                if (base->buttons & PAD_SECOND(PAD_L2 | PAD_R2)) {
                    animation_tick_scale = 2;
                }
        }
    }
    return result;
}
