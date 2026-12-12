#include "engine/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/entity.h"
#include "common.h"
#include "engine/node.h"
#include "slus.h"
#include "engine/graphics.h"

/* The selector reads entry zero. Retain the two-entry import bound. */
extern SpriteSourceEntry arc_motion_sprite_source[2];

/* Initializes the object callbacks, sub-object state, linked record, and fixed vector. */
void init_arc_motion_sprite(CdCueEffectNode *object, struct Controller *sub_object)
{
    SpriteFrameState *record;
    ObjectPosition *vector;
    CdCueEffectBody *sub_fields = &object->body;

    object->header.update_callback = update_staged_motion_effect;
    object->body.owner = sub_object;
    sub_fields->state = 0;
    sub_fields->timer = 0;

    record = object->header.sprite;
    record->color.word = 0x808080;
    select_record_entry_and_value(record, arc_motion_sprite_source, 0);

    record->scale_y = 0x1000;
    record->scale_x = 0x1000;
    register_node(&object->header, draw_linked_sprites);

    vector = object->header.position;
    vector->x.v = 0x1C00000;
    vector->y.v = 0xC00000;
    vector->z.v = 0x800000;
}
