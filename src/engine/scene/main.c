#include "common.h"
#include "shared/game_state.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "sdk/libetc.h"
#include "shared/game_work.h"
#include "shared/runtime_dispatch.h"
#include "slus/animation_tick_data.h"
#include "slus.h"

/* Sets up the hardware and the game state, then runs one scene after another. Before each scene update the play time
 * grows by animation_tick_scale. */
int main(void) {
    GameWork *game_work = &g_game_work;
    RuntimeDispatchState *scene;
    GameState *game;

    ResetCallback();
    game = GAME_STATE;
    initialize_hardware_and_game_state();
    scene = &runtime_dispatch_state;
    for (;;) {
        reset_callbacks_and_clear_vram();
        reset_runtime_slots_and_load_sounds();
        select_and_load_startup_scene();
        while (!(scene->control_flags & SCENE_LOOP_ENDS)) {
            game->ticks += animation_tick_scale;
            game_work->frame_counter++;
            scene->update();
            render_cd_wait_animation_on_new_field();
        }
    }
}
