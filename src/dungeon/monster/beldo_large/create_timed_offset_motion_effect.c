#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large/timed_offset_motion.h"


/* Create an offset object and initialize its motion and render data. */
void create_timed_offset_motion_effect(ObjectNodeHeader *unused, s16 duration, s32 offset_x, s32 offset_y, s32 offset_z) {
    s32 fixed_value;
    ObjectNodeHeader *obj;
    TimedOffsetMotionBody *work;
    ObjectPosition *prim;
    SpriteFrameState *packet;

    obj = allocate_flagged_object_node(0x212);
    if (obj != 0) {
        work = NODE_BODY(obj);
        work->timer = duration;
        obj->update_callback = D_80170BB0;
        register_node(obj, project_sprite_chain);
        packet = obj->sprite;
        packet->tpage_abr = 0x20;
        packet->depth_bias = 0;
        packet->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        prim = obj->position;
        prim->x.v = view_reference_entity.x.v;
        prim->y.v = view_reference_entity.y.v;
        prim->z.v = view_reference_entity.z.v;
        (prim->x).w.i += (offset_x);
        (prim->y).w.i += (offset_y);
        (prim->z).w.i += (offset_z);
        work->target_x = view_reference_entity.x.w.i;
        fixed_value = (u16)view_reference_entity.y.w.i;
        work->target_y = fixed_value;
        work->target_z = view_reference_entity.z.w.i;
        work->velocity_x = (-(offset_x << 16) / (duration / 8)) / 2;
        work->velocity_y = (-(offset_y << 16) / (duration / 8)) / 2;
        work->velocity_z = (-(offset_z << 16) / (duration / 8)) / 2;
        work->acceleration_x = (-(offset_x << 16) / (duration / 8)) / 4;
        work->acceleration_y = (-(offset_y << 16) / (duration / 8)) / 4;
        work->acceleration_z = (-(offset_z << 16) / (duration / 8)) / 4;
        packet = obj->sprite;
        packet->scale_y = 0x1000;
        packet->scale_x = 0x1000;
        packet->color.c.b = 0;
        packet->color.c.g = 0;
        packet->color.c.r = 0;
        __builtin_memcpy(work->sprite_commands, timed_offset_motion_effect_commands, sizeof(work->sprite_commands));
        packet->source = work->sprite_commands;
    }
}
