#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "town/menu/state.h"
#include "town/menu/state_callbacks_api.h"

/* Flags inactive objects; otherwise copies shared bytes and invokes the callback. */
void flag_inactive_object_or_run_callback(DoorDisplayBody *object, ObjectPosition *position, LitMeshSprite *mesh) {
    TownSpawnEntry *spawn_entry;

    spawn_entry = object->spawn_entry;
    if (spawn_entry != 0) {
        if (spawn_entry->active == 0) {
            NODE_MARK_REMOVE(object);
            return;
        }
    }

    mesh->color.c.r = g_game_work.view.tint.parts.tint_r;
    mesh->color.c.g = g_game_work.view.tint.parts.tint_g;
    mesh->color.c.b = g_game_work.view.tint.parts.tint_b;
    object->callback(object, position, mesh);
}
