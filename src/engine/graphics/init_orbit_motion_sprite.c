#include "engine/graphics/sprite_animation.h"
#include "shared/object_node.h"
#include "engine/effect/sine_motion_effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/sprite_source.h"
#include "common.h"
#include "engine/node.h"
#include "slus/data.h"
#include "engine/graphics.h"
#include "engine/effect.h"

struct ObjectPosition;
struct SpriteFrameState;


/* Set up the owner's sine motion sprite at (416, 96, 112) with unit scale and frame zero, and register it for
 * drawing. */
void init_orbit_motion_sprite(ObjectNodeHeader *object, struct Controller *owner)
{
    SineMotionBody *effect;
    SpriteFrameState *render_state;
    ObjectPosition *render_vector;

    object->update_callback = update_sine_motion_effect;
    effect = NODE_BODY(object);
    effect->parent = owner;
    effect->state = 0;
    effect->timer = 0;
    effect->wait = 0;

    render_state = object->sprite;
    render_state->color.word = COLOR_NEUTRAL;
    select_record_entry_and_value(render_state, orbit_motion_sprite_source, 0);

    render_state->scale_x = render_state->scale_y = ONE;
    register_node(object, draw_linked_sprites);

    render_vector = object->position;
    render_vector->x.v = WORLD_UNITS(0x1A0);
    render_vector->y.v = WORLD_UNITS(96);
    render_vector->z.v = WORLD_UNITS(112);
}
