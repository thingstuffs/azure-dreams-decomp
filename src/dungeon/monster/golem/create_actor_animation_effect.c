#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/monster/golem.h"



#include "dungeon/data.h"

/* Creates an additive effect sprite at the actor's position plus its sprite's attachment offset. Returns the node, or
 * 0 if none. */
void * create_actor_animation_effect(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *sprite)
{
    SVECTOR offsets;
    ObjectNodeHeader *object;
    ObjectPosition *object_data;
    SpriteFrameState *primitive;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = golem_object_callback;
        register_node(object, project_sprite_chain);

        primitive = object->sprite;
        primitive->animation_resource = sprite->animation_resource;
        primitive->color.c.r = primitive->color.c.g = primitive->color.c.b = COLOR_NEUTRAL_LEVEL;
        primitive->scale_x = primitive->scale_y = ONE;
        primitive->depth_bias = 1;
        primitive->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        primitive->tpage_abr |= BLEND_ADD;
        select_sprite_entry(primitive, 0x37, 0);

        object_data = object->position;
        *object_data = *position;

        offsets.vx = offsets.vy = offsets.vz = 0;
        if (get_sprite_attachment_offset(sprite->source, sprite, &offsets, 0) != 0) {
            object_data->x.w.i += offsets.vx;
            object_data->y.w.i += offsets.vy;
            object_data->z.w.i += offsets.vz;
        }
        return object;
    }
    return 0;
}
