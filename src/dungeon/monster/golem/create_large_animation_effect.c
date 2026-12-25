#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/golem.h"

#include "engine/scene.h"
#include "dungeon/data.h"

/* Creates an object, initializes its primitive, copies state, and applies queried offsets. */
void * create_large_animation_effect(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *source_sprite)
{
    SVECTOR offsets;
    ObjectNodeHeader *obj;
    ObjectPosition *dst_state;
    SpriteFrameState *prim;

    obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (obj != 0) {
        obj->update_callback = golem_object_callback;
        register_node(obj, project_sprite_chain);

        prim = obj->sprite;
        prim->animation_resource = source_sprite->animation_resource;
        prim->color.c.r = prim->color.c.g = prim->color.c.b = COLOR_NEUTRAL_LEVEL;
        prim->scale_x = prim->scale_y = ONE * 2;
        prim->depth_bias = 1;
        prim->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        prim->tpage_abr |= BLEND_ADD;
        select_sprite_entry(prim, 0x39, 0);

        dst_state = obj->position;
        *dst_state = *position;
        offsets.vx = offsets.vy = offsets.vz = 0;
        if (resolve_record_orientation_or_fallback(source_sprite->source, source_sprite,
                          &offsets, 0) != 0) {
            dst_state->x.w.i += offsets.vx;
            dst_state->y.w.i += offsets.vy;
            dst_state->z.w.i += offsets.vz;
        }
        return obj;
    }
    return 0;
}
