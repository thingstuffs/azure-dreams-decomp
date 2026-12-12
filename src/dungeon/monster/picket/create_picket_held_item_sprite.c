#include "shared/object_node.h"
#include "dungeon/monster/picket.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "engine/node.h"
#include "engine/menu.h"

/* Sparse views for fields not covered by the existing record types. */

typedef struct {
    s32 value;
} __attribute__((packed)) unaligned_s32;

#ifndef NULL
#define NULL 0
#endif

#include "dungeon/effect/tracked_sprite.h"

extern u8 item_effect_descriptor[9];


/* Creates and initializes a display object from the source position and appearance. */
/* Creates a moving display for the held item, selecting its texture by item category and preserving its
 * item data. */
void create_picket_held_item_sprite(ObjectPosition *source, SpriteFrameState *holder_sprite, ActorRecord *appearance)
{
    s32 coord_z;
    s32 record_byte;
    s32 coord_value;
    void *init_object;
    void *active_object;
    s32 zero;
    s32 sprite_size;
    SpriteFrameState *sprite;
    PicketItemDropBody *data_base;
    ObjectPosition *data_base_2;
    PicketItemDropBody *object_data;
    void *texture;
    ObjectNodeHeader *object;
    ObjectPosition *transform;

    if (((appearance->carried_item.kind) != 0) &&
        (object = allocate_flagged_object_node(0x12), object != NULL)) {
        init_object = object;
        transform = object->position;
        data_base_2 = source;
        coord_value = data_base_2->x.v;
        sprite = object->sprite;
        transform->x.v = coord_value;
        transform->y.v = data_base_2->y.v;
        coord_z = data_base_2->z.v;
        transform->velocity_y.v = 0;
        transform->velocity_x.v = 0;
        transform->velocity_z.v = 0xFFEE0000;
        transform->z.v = coord_z;
        register_node(init_object, project_sprite_chain);
        sprite->color.word = 0x808080;
        sprite_size = 0xC90;
        object_data = NODE_BODY(object);
        sprite->scale_y = sprite_size;
        sprite->scale_x = sprite_size;
        data_base = NODE_BODY(object);
        if ((appearance->carried_item.kind) == 0x12) {
            texture = item_effect_descriptor;
            sprite->source = texture;
            record_byte = holder_sprite->tile_x;
        } else {
            texture = lookup_item_category_mapped_value((appearance->carried_item.kind),
                          (appearance->carried_item.subtype));
            sprite->source = texture;
            record_byte = holder_sprite->tile_x;
        }
        active_object = object;
        data_base->tile_x = record_byte;
        record_byte = holder_sprite->tile_y;
        data_base->tile_y = record_byte;
        zero = 0;
        (*(unaligned_s32 *)&object_data->drop_item_descriptor) = (*(unaligned_s32 *)&appearance->carried_item);
        create_tracked_effect(active_object, zero, NULL, NULL);
        object->update_callback = update_picket_item_drop_effect;
    }
}
