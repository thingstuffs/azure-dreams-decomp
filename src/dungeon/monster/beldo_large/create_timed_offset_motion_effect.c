#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large/timed_offset_motion.h"

/* Start a dark additive particle at the given offset from the player and accelerate it toward the player's original
 * position. */
void create_timed_offset_motion_effect(ObjectNodeHeader *unused, s16 duration, s32 offset_x, s32 offset_y,
                                       s32 offset_z) {
    s32 target_y;
    ObjectNodeHeader *obj;
    TimedOffsetMotionBody *body;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        body = NODE_BODY(obj);
        body->lifetime_eighths = duration;
        obj->update_callback = update_beldo_large_particle;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = obj->position;
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = view_reference_entity.z.v;
        position->x.w.i += offset_x;
        position->y.w.i += offset_y;
        position->z.w.i += offset_z;
        body->target_x = view_reference_entity.x.w.i;
        target_y = (u16)view_reference_entity.y.w.i;
        body->target_y = target_y;
        body->target_z = view_reference_entity.z.w.i;
        body->velocity_x = (-(offset_x << 16) / (duration / 8)) / 2;
        body->velocity_y = (-(offset_y << 16) / (duration / 8)) / 2;
        body->velocity_z = (-(offset_z << 16) / (duration / 8)) / 2;
        body->acceleration_x = (-(offset_x << 16) / (duration / 8)) / 4;
        body->acceleration_y = (-(offset_y << 16) / (duration / 8)) / 4;
        body->acceleration_z = (-(offset_z << 16) / (duration / 8)) / 4;
        sprite = obj->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        __builtin_memcpy(body->sprite_commands, timed_offset_motion_effect_commands, sizeof(body->sprite_commands));
        sprite->source = body->sprite_commands;
    }
}
