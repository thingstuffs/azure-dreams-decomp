#include "common.h"
#include "shared/object_flags.h"
#include "shared/game_work.h"

#include "engine/camera.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "slus/node_update_data.h"

#include "town/map.h"

/* Runs node callbacks, removes flagged nodes, and updates movement and drawing state. */
void update_nodes_and_render_frame(void) {
    GameWork *game_work = &g_game_work;
    s32 mode;
    if ((node_update_mode == NODE_UPDATE_NORMAL) && (game_work->map.cells != NULL)) {
        build_screen_outline(&game_work->view, game_work->view.outline, 0);
        copy_and_scale_screen_outline_points();
    }
    run_active_node_callbacks();
    if (object_removal_flags & OBJECT_REMOVE_PENDING) {
        remove_marked_active_nodes();
    }
    mode = node_update_mode;
    object_removal_flags = 0;
    if (mode == NODE_UPDATE_NORMAL) {
        integrate_active_node_vectors();
        run_view_callbacks();
        if (game_work->map.cells != NULL) {
            refresh_see_through_tiles_from_camera();
            draw_shaded_map_tiles();
        }
    }
    dispatch_registered_draw_callbacks();
    append_draw_mode_primitive();
}
