/* Requests scene state 0x21 when the floor and save-state checks pass, or queues a floor module read. */
#include "dungeon/actor/action_control_dispatch_g00352.h"
#include "engine/runtime.h"
#include "dungeon/actor.h"
#include "engine/resource.h"
#include "engine/cd_commands.h"
#include "shared/game_state.h"

/* Invokes action 0x21 once when its conditions hold, or runs the default action. */
void request_scene_or_reload_level_module_a(void) {
    GameState *state;

    if (scene_mode_code == 0x11) {
        state = GAME_STATE;
        if (state->dungeon_mode_state == 0 && current_dungeon_floor == 0x28 &&
            test_resident_bit(0xa2) == 0 && state->ending_requested == 0) {
            state->ending_requested = 1;
            request_scene_dispatch_state(0x21);
            (&sprite_bundle_loaded)[0] = 0;
            return;
        }
    }
    Control_CD(CdlReadN, &level_module_read_descriptor_a, 0);
    drain_cd_command_queue();
}

/*
 * Requests scene state 0x21 on floor 0x28 in mode 0x11 when the save and resident-bit gates permit
 * it, marking the request pending. Otherwise submits and drains CD task 6.
 */
void request_ending_scene_or_load_floor_module_b(void) {
    if (scene_mode_code == 0x11) {
        if (GAME_STATE->dungeon_mode_state == 0 && current_dungeon_floor == 0x28 &&
            test_resident_bit(0xA2) == 0 && GAME_STATE->ending_requested == 0) {
            GAME_STATE->ending_requested = 1;
            request_scene_dispatch_state(0x21);
            sprite_bundle_loaded = 0;
            return;
        }
    }
    func_8003E4FC(6, level_module_read_descriptor_b, 0);
    drain_cd_command_queue();
}
