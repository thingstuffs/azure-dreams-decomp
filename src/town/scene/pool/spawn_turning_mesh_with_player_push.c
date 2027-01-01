#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "slus.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "town/minigame.h"
#include "town/scene.h"
#include "town/minigame/object.h"

/* Creates the proximity-triggered mesh object at its fixed place and marks the caller for removal. */
#include "town/minigame/object_setup.h"

void spawn_turning_mesh_with_player_push(TownObjectRecord *caller_data, ObjectPosition *unused_position,
                                         struct SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *obj;
    LitMeshSprite *mesh;
    TurningMeshBody *body;
    ObjectPosition *position;

    obj = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (obj != NULL) {
        register_node(obj, draw_linked_lit_meshes);
        obj->update_callback = update_turning_mesh_and_move_player;
        mesh = (LitMeshSprite *)obj->sprite;
        mesh->scale[0] = ONE;
        mesh->scale[1] = ONE;
        mesh->scale[2] = ONE;
        mesh->color.word = COLOR_NEUTRAL;
        body = NODE_BODY(obj);
        mesh->rotation[2] = 0;
        mesh->mesh_index = 0x60;
        position = obj->position;
        position->x.v = WORLD_UNITS(1344);
        position->y.v = WORLD_UNITS(560);
        position->z.v = 0;
        body->interaction_script = proximity_triggered_interaction_script_pointer;
        init_scene_script_collider(&body->scene, position, proximity_triggered_object_bounds);
    }
    NODE_MARK_REMOVE(caller_data);
}
