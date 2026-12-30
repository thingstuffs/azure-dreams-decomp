#include "common.h"
#include "slus.h"
#include "shared/game_work.h"
#include "engine/node.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/map/object.h"

/* Set up the player-spun object as mesh 31 at Z -160, unrotated and at unit scale with the view tint. */
void init_player_spun_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    LitMeshSprite *mesh = (LitMeshSprite *)sprite;
    u8 blue;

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
    mesh->color.c.r = g_game_work.view.tint.parts.r;
    mesh->color.c.g = g_game_work.view.tint.parts.g;
    blue = g_game_work.view.tint.parts.b;
    mesh->mesh_index = 0x1F;
    mesh->color.c.b = blue;
    position->z.v = WORLD_UNITS(-160);
}
