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
    SpriteFrameState *control;
    ColorCyclingPulseBody *node;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        node = NODE_BODY(object);
        node->ticks_remaining = 0x1E;
        node->total_ticks = 0x1E;
        object->update_callback = update_color_cycling_pulse;
        register_node(object, project_sprite_chain);

        control = object->sprite;

        control->tpage_abr = BLEND_ADD;
        control->flags = control->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

        position = object->position;
        position->x.v = origin->x.v;
        position->y.v = origin->y.v;
        position->z.v = origin->z.v + 0x180000;

        control = object->sprite;

        control->scale_x = ONE * 5 / 4;
        control->scale_y = ONE * 5 / 4;
        control->color.c.b = 0;
        control->color.c.g = 0;
        control->color.c.r = 0;
        control->depth_bias = 0;
        control->flags |= SPRITE_HIDDEN;

        __builtin_memcpy(&node->parts[0], color_cycling_pulse_sprite_sources + 0, sizeof(node->parts[0]));
        __builtin_memcpy(&node->parts[1], color_cycling_pulse_sprite_sources + 0xC, sizeof(node->parts[0]));
        __builtin_memcpy(&node->parts[2], color_cycling_pulse_sprite_sources + 0x18, sizeof(node->parts[0]));
        __builtin_memcpy(&node->parts[3], color_cycling_pulse_sprite_sources + 0x24, sizeof(node->parts[0]));
        control->source = node->parts;
    }
}
