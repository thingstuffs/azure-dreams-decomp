#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"

#include "shared/vector.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/effect.h"

struct ObjectPosition;
struct SpriteFrameState;

/* Initialize object state, callbacks, settings, and vector values. */
void init_color_fade_effect(ObjectNodeHeader *object, struct Controller *owner)
{
    CdCueEffectBody *state;
    SpriteFrameState *settings;
    ObjectPosition *vector;

    object->update_callback = update_color_fade_effect;
    state = NODE_BODY(object);
    state->owner = owner;
    state->state = 0;
    state->timer = 0;
    state->index = 0;
    state->completion = 0;

    settings = object->sprite;
    settings->source = color_fade_visual_data;
    settings->color.word = 0;
    settings->scale_x = settings->scale_y = ONE;

    register_node(object, draw_linked_sprites);

    vector = object->position;
    vector->x.v = WORLD_UNITS(152);
    vector->y.v = WORLD_UNITS(128);
    vector->z.v = WORLD_UNITS(160);
}
