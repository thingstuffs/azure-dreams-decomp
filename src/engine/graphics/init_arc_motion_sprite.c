#include "engine/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/entity.h"
#include "common.h"
#include "engine/node.h"
#include "slus.h"
#include "engine/graphics.h"

#include "engine/graphics/arc_motion_sprite_data.h"

/* Initializes the object callbacks, sub-object state, linked record, and fixed vector. */
void init_arc_motion_sprite(ObjectNodeHeader *object, struct Controller *sub_object)
{
    SpriteFrameState *record;
    ObjectPosition *vector;
    CdCueEffectBody *sub_fields = NODE_BODY(object);

    object->update_callback = update_staged_motion_effect;
    sub_fields->owner = sub_object;
    sub_fields->state = 0;
    sub_fields->timer = 0;

    record = object->sprite;
    record->color.word = COLOR_NEUTRAL;
    select_record_entry_and_value(record, arc_motion_sprite_source, 0);

    record->scale_x = record->scale_y = ONE;
    register_node(object, draw_linked_sprites);

    vector = object->position;
    vector->x.v = WORLD_UNITS(0x1C0);
    vector->y.v = WORLD_UNITS(192);
    vector->z.v = WORLD_UNITS(128);
}
