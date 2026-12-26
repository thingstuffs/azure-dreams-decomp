#include "common.h"
#include "town.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#include "town/event/state.h"
#include "town/menu.h"

/* Creates a white effect with scale 0x1800 and installs its fade-and-shrink callback. */
void create_shrinking_white_fade_effect(ObjectPosition *position) {
    SpriteFrameState *model;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, position, fade_effect_and_mark_cleanup, 0);
    if (object != NULL) {
        model = object->sprite;
        initialize_sprite_defaults(NODE_BODY(object), model, 0x3A1);
        model->offset_x = 0x1800;
        model->scale_y = ONE * 3 / 2;
        model->scale_x = ONE * 3 / 2;
        model->color.c.r = model->color.c.g = model->color.c.b = 0xFF;
        model->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    }
}
