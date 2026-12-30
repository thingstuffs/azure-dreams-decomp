#include "town/map/yorozu_props.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/dungeon_delay_views.h"
#include "shared/sprite_frame_state.h"
#include "town/map.h"
#include "engine/script.h"

/* Alternates the rendered mesh between the two indices supplied by the Yorozu prop table. */
void toggle_prop_mesh_on_interaction(TownObjectRecord *prop, ObjectPosition *unused_position, LitMeshSprite *mesh,
                                     s32 unused_value2) {
    s16 state;
    const s32 *mesh_indices;

    state = prop->phase;
    mesh_indices = prop->tail.mesh_prop.mesh_indices;

    switch (state) {
    case 0:
        if (is_runtime_script_or_map_change_pending() == 0) {
            return;
        }
        if (check_town_target_and_callback(prop) == 0) {
            return;
        }
        mesh->mesh_index = mesh_indices[1];
        prop->phase++;
        return;
    case 1:
    case 3:
        if ((is_runtime_script_or_map_change_pending() == 0) || (check_town_target_and_callback(prop) == 0)) {
            prop->phase = (prop->phase + 1) & 3;
        }
        return;
    case 2:
        if (is_runtime_script_or_map_change_pending() == 0) {
            return;
        }
        if (check_town_target_and_callback(prop) == 0) {
            return;
        }
        mesh->mesh_index = mesh_indices[0];
        prop->phase++;
        return;
    }
}
