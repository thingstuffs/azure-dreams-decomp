#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/vector.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/effect.h"

struct ObjectPosition;
struct SpriteFrameState;


/* Set up the first fade-in/out visual in black at unit scale at (56, 40, 144) and register it for drawing. */
void init_fade_in_out_effect(ObjectNodeHeader *object, struct Controller *owner)
{
    CdCueEffectBody *effect;
    SpriteFrameState *render_state;
    ObjectPosition *render_vector;
    void *sprite_source;

    object->update_callback = update_fade_in_out_effect;
    effect = NODE_BODY(object);
    effect->owner = owner;
    effect->state = 0;
    effect->timer = 0;
    effect->visual_index = 0;
    effect->trigger = CUE_SIGNAL_CLEAR;

    render_state = object->sprite;
    render_state->color.word = 0;
    sprite_source = fade_effect_visual_table[effect->visual_index];
    render_state->scale_x = render_state->scale_y = ONE;
    render_state->source = sprite_source;

    register_node(object, draw_linked_sprites);

    render_vector = object->position;
    render_vector->x.v = WORLD_UNITS(56);
    render_vector->y.v = WORLD_UNITS(40);
    render_vector->z.v = WORLD_UNITS(144);
}
