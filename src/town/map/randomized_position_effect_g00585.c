#include "engine/graphics/sprite_animation.h"
#include "shared/entity.h"
/* Randomized position effect.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AAD70.
 */
#include "town/map/randomized_position_effect_g00585.h"
#include "town/map/timed_primitive_body.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "engine/window.h"

/* Creates an effect at the supplied position and initializes its sprite and random state. */
void *create_randomized_position_effect(ObjectPosition *source_position) {

    s32 random_offset;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    TimedPrimitiveBody *effect_state;

    object = allocate_flagged_object_node(0x212);
    if (object != NULL) {
        position = object->position;
        sprite = object->sprite;
        object->update_callback = &fade_timed_primitive;
        register_node(object, project_sprite_chain);
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;
        select_record_entry_and_value(sprite, &radial_sprite_entries, 0);
        sprite->color.c.b = 0xFF;
        sprite->color.c.g = 0xFF;
        sprite->color.c.r = 0xFF;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->tpage_abr = 0x60;
        sprite->flags = (u16) (sprite->flags | 0xC);
        random_offset = scale_random_by_limit(7);
        effect_state = NODE_BODY(object);
        effect_state->ticks_left = (s16) (random_offset + scale_random_by_limit(7));
    }
    return object;
}

/* Use the low half of each spread as the random limit and the full signed word to center the range. */
void build_randomized_offset_records(const ObjectPosition *origin, const IntVector3 *spread, s32 count) {

    ObjectPosition record;
    s32 index;
    s32 z;

    if (count != 0) {
        index = 0;
        rand();
        record.z.w.i = origin->z.w.i;
        record.velocity_z.w.i = -4;
        while (index < count) {
            index++;
            record.x.w.i = (origin->x.w.i + scale_random_by_limit((u16)spread->x)) - (spread->x / 2);
            record.y.w.i = (origin->y.w.i + scale_random_by_limit((u16)spread->y)) - (spread->y / 2);
            z = ((u16)origin->z.w.i - scale_random_by_limit((u16)spread->z)) - (spread->z / 2);
            record.z.w.i = z;
            create_randomized_position_effect(&record);
        }
    }
}
