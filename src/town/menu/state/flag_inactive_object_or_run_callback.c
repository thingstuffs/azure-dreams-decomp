#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "town/menu/state.h"
#include "town/menu/state_callbacks_api.h"

/* Retire the door if its spawn entry is inactive. Otherwise tint the mesh with the view color and run the door
 * callback. */
void flag_inactive_object_or_run_callback(DoorDisplayBody *door, ObjectPosition *position, LitMeshSprite *mesh) {
    TownSpawnEntry *spawn_entry;

    spawn_entry = door->spawn_entry;
    if (spawn_entry != NULL) {
        if (spawn_entry->active == 0) {
            NODE_MARK_REMOVE(door);
            return;
        }
    }

    mesh->color.c.r = g_game_work.view.tint.parts.r;
    mesh->color.c.g = g_game_work.view.tint.parts.g;
    mesh->color.c.b = g_game_work.view.tint.parts.b;
    door->callback(door, position, mesh);
}
