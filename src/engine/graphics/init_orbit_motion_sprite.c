#include "engine/graphics/sprite_animation.h"
#include "shared/object_node.h"
#include "slus/jtbl_800517CC.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/sprite_source.h"
#include "common.h"
#include "engine/node.h"
#include "slus/data.h"
#include "engine/graphics.h"
#include "engine/effect.h"

/* callback/update-function pointers, assigned by address only */
struct ObjectPosition;
struct SpriteFrameState;

/* struct Elem / struct Dst mirror the layout used by the already-matched
 * func_8003DB94 (src/code.c), extended with the extra fields (0x1C/0x1E)
 * this function also touches — the real struct is larger than what
 * func_8003DB94 alone accesses. */


/* Sub-record living at offset 0x20 of the top-level object: a word value
 * followed by three shorts. */
/* Top-level object initialized by this function. */
/* Initializes the object's slot state, callbacks, and default rendering values. */
void init_orbit_motion_sprite(ObjectNodeHeader *object, struct Controller *slot)
{
    SineMotionBody *slot_state;
    SpriteFrameState *render_state;
    ObjectPosition *render_vector;

    object->update_callback = update_sine_motion_effect;
    slot_state = NODE_BODY(object);
    slot_state->parent = slot;
    slot_state->state = 0;
    slot_state->timer = 0;
    slot_state->wait = 0;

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
