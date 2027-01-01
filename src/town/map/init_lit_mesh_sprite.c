#include "town/scene/object.h"
#include "slus.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/node.h"
#include "town/map/object.h"
#include "town/map/object/lit_mesh_objects.h"
#include "town/scene.h"

/* Set mesh 6 at Z -160 with the view tint. The player's speed nearby adds to its spin. */
void init_lit_mesh_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    LitMeshSprite *mesh = (LitMeshSprite *)sprite;
    NODE_HEADER(object)->update_callback = update_player_spun_object;
    register_node(NODE_HEADER(object), draw_linked_lit_meshes);
    object->work_66 = 0;
    mesh->scale[0] = ONE;
    mesh->scale[1] = ONE;
    mesh->scale[2] = ONE;
    mesh->clut = 0;
    mesh->flags = 0;
    mesh->tpage_abr = 0;
    mesh->rotation[0] = 0;
    mesh->rotation[1] = 0;
    mesh->rotation[2] = 0;
    mesh->frame_entry = NULL;
    mesh->frame_index = 0;
    mesh->frame_ticks = 0;
    mesh->color.c.r = g_game_work.view.tint.c.r;
    mesh->color.c.g = g_game_work.view.tint.c.g;
    mesh->color.c.b = g_game_work.view.tint.c.b;
    mesh->mesh_index = 6;
    position->z.v = WORLD_UNITS(-160);
}
