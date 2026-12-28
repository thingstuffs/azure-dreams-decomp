#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/vector.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/effect.h"

struct ObjectPosition;
struct SpriteFrameState;

/* Struct pointed to by S_80051E94.ptr (offset 0xC). */
/* Sub-object embedded at offset 0x20 of S_80051E94 ("Entity"-style object). */
/* Struct pointed to by S_80051E94.vecPtr (offset 0x8); populated by
 * register_node as a side effect and then filled in here with three
 * 16.16-fixed-point constants (integer part only, low half zero). */


/* Common "Entity"/"Obj" object layout used across code.c: update_func at 0x10. */
/* Initialize an object's update callback, sub-object, lookup defaults, and fixed-point vector. */
void init_fade_in_out_effect(ObjectNodeHeader *object, struct Controller *owner)
{
    CdCueEffectBody *sub_state;
    SpriteFrameState *render_state;
    ObjectPosition *render_vector;
    void *kind_value;

    object->update_callback = update_fade_in_out_effect;
    sub_state = NODE_BODY(object);
    sub_state->owner = owner;
    sub_state->state = 0;
    sub_state->timer = 0;
    sub_state->visual_index = 0;
    sub_state->trigger = 0;

    render_state = object->sprite;
    render_state->color.word = 0;
    kind_value = fade_effect_visual_table[sub_state->visual_index];
    render_state->scale_x = render_state->scale_y = ONE;
    render_state->source = kind_value;

    register_node(object, draw_linked_sprites);

    render_vector = object->position;
    render_vector->x.v = WORLD_UNITS(56);
    render_vector->y.v = WORLD_UNITS(40);
    render_vector->z.v = WORLD_UNITS(144);
}
