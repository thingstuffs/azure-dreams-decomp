#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"

#include "shared/vector.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/effect.h"

struct ObjectPosition;
struct SpriteFrameState;

/* Sets up the color fade sprite of the credits cue: black at first, at unit scale and a fixed place. */
void init_color_fade_effect(ObjectNodeHeader *object, struct Controller *owner)
{
    CdCueEffectBody *effect;
    SpriteFrameState *settings;
    ObjectPosition *vector;

    object->update_callback = update_color_fade_effect;
    effect = NODE_BODY(object);
    effect->owner = owner;
    effect->state = 0;
    effect->timer = 0;
    effect->visual_index = 0;
    effect->trigger = CUE_SIGNAL_CLEAR;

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
