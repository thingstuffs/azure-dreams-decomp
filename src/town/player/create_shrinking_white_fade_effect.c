#include "common.h"
#include "town.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "town/event/state.h"
#include "town/menu.h"

/* Creates a white effect with scale 0x1800 and installs its fade-and-shrink callback. */
void create_shrinking_white_fade_effect(ObjectPosition *position) {
    LitMeshSprite *mesh;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, position, fade_effect_and_mark_cleanup, 0);
    if (object != NULL) {
        mesh = (LitMeshSprite *)object->sprite;
        initialize_and_register_lit_mesh(NODE_BODY(object), mesh, 0x3A1);
        mesh->scale[2] = 0x1800;
        mesh->scale[1] = ONE * 3 / 2;
        mesh->scale[0] = ONE * 3 / 2;
        mesh->color.c.r = mesh->color.c.g = mesh->color.c.b = COLOR_CHANNEL_MAX;
        mesh->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    }
}
