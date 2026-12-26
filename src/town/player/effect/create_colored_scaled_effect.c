#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/event/state.h"
#include "town/menu.h"
#include "town/player/effect.h"



/* Creates an object and initializes its model scale, color, and flags. */
void create_colored_scaled_effect(ObjectPosition *position) {
    SpriteFrameState *model;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, position, fade_and_grow_effect, 0);
    if (object != NULL) {
        model = object->sprite;
        initialize_sprite_defaults(NODE_BODY(object), model, 0x3A1);
        model->offset_x = 0xC00;
        model->scale_y = ONE * 3 / 4;
        model->scale_x = ONE * 3 / 4;
        model->color.c.r = model->color.c.g = model->color.c.b = 0xFF;
        model->flags |= SPRITE_SHADE_TEXTURE | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    }
}
