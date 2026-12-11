/* Recovered retail twin. */
#include "common.h"
#include "town.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#ifndef NULL
#define NULL 0
#endif

extern void *create_town_effect_object(struct ObjectNodeHeader *parent, struct IntVector3 *position, void *update_callback, void *state_callback);
#include "town/menu.h"

/* Creates a white effect with scale 0x1800 and installs its fade-and-shrink callback. */
void create_shrinking_white_fade_effect(struct IntVector3 *position) {
    SpriteFrameState *model;
    ObjectNodeHeader *object;

    object = create_town_effect_object(0, position, fade_effect_and_mark_cleanup, 0);
    if (object != NULL) {
        model = object->sprite;
        initialize_sprite_defaults(NODE_BODY(object), model, 0x3A1);
        model->offset_x = 0x1800;
        model->scale_y = 0x1800;
        model->scale_x = 0x1800;
        model->color.c.b = 0xFF;
        model->color.c.g = 0xFF;
        model->color.c.r = 0xFF;
        model->flags = (u16) (model->flags | 0x1C);
    }
}
