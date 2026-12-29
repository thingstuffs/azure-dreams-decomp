#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"

/* Create a 30-tick sprite 120 units above the source. A nonzero variant reverses the rotation. */
void create_rotating_clipped_sprite(ObjectPosition *source_pos, s16 variant) {
    ObjectPosition *position;
    SpriteFrameState *sprite;
    RotatingClippedSpriteBody *body;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        body = NODE_BODY(object);
        body->ticks_remaining = 0x1E;
        body->unk_1A = 0x1E;
        if (variant == CLIPPED_SPRITE_INCREASE_ANGLE) {
            object->update_callback = tick_rotating_rect_effect;
        } else {
            object->update_callback = update_reverse_rotating_clipped_sprite;
        }
        register_node(object, project_sprite_chain);
        sprite = object->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = object->position;
        position->x.v = source_pos->x.v;
        position->y.v = source_pos->y.v;
        position->z.v = source_pos->z.v - 0x780000;
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->flags |= SPRITE_HIDDEN;
        __builtin_memcpy(&body->part, &encounter_sprite_texture_template, sizeof(body->part));
        sprite->source = &body->part;
    }
}
