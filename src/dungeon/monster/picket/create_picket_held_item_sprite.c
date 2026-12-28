#include "shared/object_node.h"
#include "dungeon/monster/picket.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "engine/node.h"
#include "engine/menu.h"




#include "dungeon/effect/tracked_sprite.h"
#include "shared/item_ids.h"



/* Creates and initializes a display object from the source position and appearance. */
/* Creates a moving display for the held item, selecting its texture by item category and preserving its
 * item data. */
void create_picket_held_item_sprite(ObjectPosition *origin, SpriteFrameState *holder_sprite, ActorRecord *actor)
{
    s32 coord_z;
    s32 record_byte;
    s32 coord_value;
    void *init_object;
    void *active_object;
    SpriteFrameState *sprite;
    ActorRecord *data_base;
    ActorRecord *object_data;
    void *texture;
    ObjectNodeHeader *object;
    ObjectPosition *transform;

    if ((actor->creature.carried_item.kind != ITEM_KIND_NONE) &&
        (object = allocate_flagged_object_node(NODE_WITH_SPRITE), object != NULL)) {
        init_object = object;
        transform = object->position;
        coord_value = origin->x.v;
        sprite = object->sprite;
        transform->x.v = coord_value;
        transform->y.v = origin->y.v;
        coord_z = origin->z.v;
        transform->velocity_x.v = transform->velocity_y.v = 0;
        transform->velocity_z.v = WORLD_UNITS(-18);
        transform->z.v = coord_z;
        register_node(init_object, project_sprite_chain);
        sprite->color.word = COLOR_NEUTRAL;
        object_data = NODE_BODY(object);
        sprite->scale_x = sprite->scale_y = 0xC90;
        data_base = NODE_BODY(object);
        if (actor->creature.carried_item.kind == ITEM_KIND_EGG) {
            texture = item_effect_descriptor;
            sprite->source = texture;
            record_byte = holder_sprite->tile_x;
        } else {
            texture = lookup_item_category_mapped_value(actor->creature.carried_item.kind,
                          actor->creature.carried_item.subtype);
            sprite->source = texture;
            record_byte = holder_sprite->tile_x;
        }
        active_object = object;
        data_base->tail.scratch.picket_drop.tile_x = record_byte;
        record_byte = holder_sprite->tile_y;
        data_base->tail.scratch.picket_drop.tile_y = record_byte;
        object_data->creature.carried_item = actor->creature.carried_item;
        create_tracked_effect(active_object, 0, NULL, NULL);
        object->update_callback = update_carried_item_drop_effect;
    }
}
