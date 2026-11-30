#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "records/Rec_func_80172D08_arg1.h"
#include "engine/node.h"
#include "dungeon/monster/golem.h"

#include "engine/scene.h"
#include "dungeon/data.h"

/* Creates an object, initializes its primitive, copies state, and applies queried offsets. */
void * create_large_animation_effect(ActorRecord *unused, ObjectPosition *position, SpriteFrameState *source)
{
    GteOffset offsets;
    ObjectNodeHeader *obj;
    ObjectPosition *dst_state;
    SpriteFrameState *prim;

    obj = allocate_flagged_object_node(0x312);
    if (obj != 0) {
        obj->update_callback = golem_object_callback;
        register_node(obj, project_sprite_chain);

        prim = obj->sprite;
        prim->animation_resource = source->animation_resource;
        prim->color.c.b = 0x80;
        prim->color.c.g = 0x80;
        prim->color.c.r = 0x80;
        prim->scale_y = 0x2000;
        prim->scale_x = 0x2000;
        prim->depth_bias = 1;
        prim->flags |= 0xC;
        prim->tpage_abr |= 0x20;
        select_sprite_entry(prim, 0x39, 0);

        {
            dst_state = obj->position;
            *dst_state = *position;
            offsets.distance[2] = 0;
            offsets.distance[1] = 0;
            offsets.distance[0] = 0;
            if (resolve_record_orientation_or_fallback(source->source, source,
                              &offsets.orientation, 0) != 0) {
                dst_state->x.w.i += offsets.distance[0];
                dst_state->y.w.i += offsets.distance[1];
                dst_state->z.w.i += offsets.distance[2];
            }
        }
        return obj;
    }
    return 0;
}
