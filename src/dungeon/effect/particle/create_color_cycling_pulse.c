#include "shared/sprite_frame_state.h"
#include "dungeon/effect/particle.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"


/* Create and initialize an object at the supplied position with a fixed Z offset. */
void create_color_cycling_pulse(ObjectPosition *origin)
{
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ColorCyclingPulseBody *body;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->ticks_remaining = 0x1E;
        body->total_ticks = 0x1E;
        object->update_callback = update_color_cycling_pulse;
        register_node(object, project_sprite_chain);

        sprite = object->sprite;

        sprite->tpage_abr = BLEND_ADD;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

        position = object->position;
        position->x.v = origin->x.v;
        position->y.v = origin->y.v;
        position->z.v = origin->z.v + 0x180000;

        sprite = object->sprite;

        sprite->scale_x = ONE * 5 / 4;
        sprite->scale_y = ONE * 5 / 4;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_HIDDEN;

        __builtin_memcpy(&body->parts[0], color_cycling_pulse_sprite_sources + 0, sizeof(body->parts[0]));
        __builtin_memcpy(&body->parts[1], color_cycling_pulse_sprite_sources + 0xC, sizeof(body->parts[0]));
        __builtin_memcpy(&body->parts[2], color_cycling_pulse_sprite_sources + 0x18, sizeof(body->parts[0]));
        __builtin_memcpy(&body->parts[3], color_cycling_pulse_sprite_sources + 0x24, sizeof(body->parts[0]));
        sprite->source = body->parts;
    }
}
