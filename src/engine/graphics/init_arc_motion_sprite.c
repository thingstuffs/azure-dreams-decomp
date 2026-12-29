#include "engine/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/entity.h"
#include "common.h"
#include "engine/node.h"
#include "slus.h"
#include "engine/graphics.h"

#include "engine/graphics/arc_motion_sprite_data.h"

/* Start the owner's arc sprite at (448, 192, 128) with unit scale and frame zero. Register it for staged motion and
 * drawing. */
void init_arc_motion_sprite(ObjectNodeHeader *object, struct Controller *owner)
{
    SpriteFrameState *sprite;
    ObjectPosition *vector;
    CdCueEffectBody *effect = NODE_BODY(object);

    object->update_callback = update_staged_motion_effect;
    effect->owner = owner;
    effect->state = 0;
    effect->timer = 0;

    sprite = object->sprite;
    sprite->color.word = COLOR_NEUTRAL;
    select_record_entry_and_value(sprite, arc_motion_sprite_source, 0);

    sprite->scale_x = sprite->scale_y = ONE;
    register_node(object, draw_linked_sprites);

    vector = object->position;
    vector->x.v = WORLD_UNITS(0x1C0);
    vector->y.v = WORLD_UNITS(192);
    vector->z.v = WORLD_UNITS(128);
}
