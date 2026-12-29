#include "engine/graphics/sprite_animation.h"
#include "shared/entity.h"
/* Scatter fading sprites at random offsets above the origin and give each a random lifetime. */
#include "town/map/randomized_position_effect_g00585.h"
#include "town/map/timed_primitive_body.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "engine/window.h"

/* Create a fading sprite at the supplied whole coordinates and set its lifetime to the sum of two random draws. */
void *create_fading_sprite_with_random_lifetime(ObjectPosition *source_position) {

    s32 random_offset;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    TimedPrimitiveBody *effect_state;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        position = object->position;
        sprite = object->sprite;
        object->update_callback = &fade_timed_primitive;
        register_node(object, project_sprite_chain);
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;
        select_record_entry_and_value(sprite, &radial_sprite_entries, 0);
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_CHANNEL_MAX;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        random_offset = scale_random_by_limit(7);
        effect_state = NODE_BODY(object);
        effect_state->ticks_left = random_offset + scale_random_by_limit(7);
    }
    return object;
}

/* Creates count effects at random offsets: X and Y up to half the spread to either side of the origin, Z between half
 * the spread and one and a half spreads above it. */
void spawn_effects_at_random_offsets(const ObjectPosition *origin, const IntVector3 *spread, s32 count) {

    ObjectPosition spawn_position;
    s32 index;
    s32 z;

    if (count != 0) {
        index = 0;
        rand();
        spawn_position.z.w.i = origin->z.w.i;
        spawn_position.velocity_z.w.i = -4;
        while (index < count) {
            index++;
            spawn_position.x.w.i = (origin->x.w.i + scale_random_by_limit(spread->x)) - (spread->x / 2);
            spawn_position.y.w.i = (origin->y.w.i + scale_random_by_limit(spread->y)) - (spread->y / 2);
            z = ((u16)origin->z.w.i - scale_random_by_limit(spread->z)) - (spread->z / 2);
            spawn_position.z.w.i = z;
            create_fading_sprite_with_random_lifetime(&spawn_position);
        }
    }
}
