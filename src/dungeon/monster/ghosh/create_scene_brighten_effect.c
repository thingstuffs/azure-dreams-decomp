#include "shared/sprite_frame_state.h"
#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/node.h"

/* Creates a zero-sized black sprite at the origin with a copied 12-byte entry from ghosh_sprite_payload_template and its
 * update callbacks. */
void create_scene_brighten_effect(void)
{
    ObjectNodeHeader *object;
    GhoshBrightenBody *effect;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != 0) {
        object->update_callback = brighten_scene_tint;
        register_node(object, draw_linked_sprites);

        position = object->position;
        position->x.w.i = position->y.w.i = position->z.w.i = 0;

        sprite = object->sprite;
        sprite->scale_y = 0;
        sprite->scale_x = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;

        effect = NODE_BODY(object);
        effect->sprite_source = ghosh_sprite_payload_template;
        sprite->source = &effect->sprite_source;
    }
}
