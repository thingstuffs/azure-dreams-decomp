#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "sdk/libc.h"
#include "engine/node.h"





/* Creates an object with randomized initial state and source-derived offsets. */
void *create_randomized_offset_object(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *sprite)
{
    SVECTOR delta;
    s32 random_value;
    ObjectNodeHeader *object;
    RandomizedOffsetObjectBody *work;
    SpriteFrameState *node;
    SpriteFrameState *source;
    ObjectPosition *copy;

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &NODE_HEADER(actor)->next);
    if (object != NULL) {
        object->update_callback = &update_line_effect_toward_target;
        register_node(object, project_sprite_chain);
        work = NODE_BODY(object);

        random_value = rand();
        work->elevation_angle = random_value % 0x1000;

        random_value = rand();
        work->azimuth_angle = random_value % 0x1000;

        work->owner = actor;
        work->owner_position = origin;
        work->owner_sprite = sprite;
        work->source_actor = actor;

        node = object->sprite;
        node->animation_resource = sprite->animation_resource;
        node->color.c.r = node->color.c.g = node->color.c.b = COLOR_NEUTRAL_LEVEL;
        node->scale_x = node->scale_y = ONE;
        node->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        node->tpage_abr |= BLEND_ADD;
        select_sprite_entry(node, 0x3F, 0);

        copy = object->position;
        *copy = *origin;

        delta.vx = delta.vy = delta.vz = 0;
        source = work->owner_sprite;
        if (resolve_record_orientation_or_fallback(source->source, source, &delta, 3) != 0) {
            copy->x.w.i += delta.vx;
            copy->y.w.i += delta.vy;
            copy->z.w.i += delta.vz;
            work->attach_offset_x = delta.vx;
            work->attach_offset_y = delta.vy;
            work->attach_offset_z = delta.vz;
        } else {
            work->attach_offset_x = 0;
            work->attach_offset_y = 0;
            work->attach_offset_z = -0x40;
        }
        return object;
    }
    return NULL;
}
