#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/node.h"

#include "town/map/display_fade_g00643.h"
#include "shared/entity.h"

/* Create an object at the supplied position and initialize its callback and display data. */
void create_positioned_callback_object(SignedPair16 *position, void (*callback)(), SpritePartTexture *source)
{
    ObjectNodeHeader *object;
    SpriteFrameState *field_base;
    TimedColorFadeObject *body;
    s32 neutral_color;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != 0) {
        body = NODE_BODY(object);
        object->update_callback = callback;
        object->position->x.w.i = position->x;
        object->position->y.w.i = position->y;
        register_node(object, draw_linked_sprites);
        neutral_color = COLOR_NEUTRAL;
        body->timer = 0x1E;
        field_base = object->sprite;
        field_base->scale_x = field_base->scale_y = ONE;
        field_base->source = source;
        field_base->color.word = neutral_color;
        field_base->tpage_abr = BLEND_ADD_QUARTER;
    }
}
