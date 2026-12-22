#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/monster/cyclone/bobbing_motion.h"
#include "dungeon/monster/cyclone.h"

/* Create a render object and initialize its position and motion toward a directional target. */
void *create_directional_target_object(ActorRecord *emitter, ObjectPosition *position, SpriteFrameState *sprite)
{
    ActorRecord *emitter_copy;
    ObjectPosition target_position;
    SVECTOR position_offset;
    u16 direction_flags;
    s32 direction_offset;
    ObjectPosition *position_data;
    CycloneBobbingMotionBody *motion_data;
    ObjectNodeHeader * object;
    ObjectPosition *transform;
    SpriteFrameState *source_copy;
    SpriteFrameState *render;
    void *result;
    position_data = position;
    source_copy = sprite;
    direction_flags = emitter->facing;
    emitter_copy = emitter;
    target_position = *position_data;
    direction_offset = (direction_flags >> 8) & 0xE;
    target_position.x.w.i += (dir_step_x[direction_offset >> 1]
        * emitter->tail.scratch.cyclone.offset) * 0x40;
    target_position.y.w.i += (dir_step_y[direction_offset >> 1] * emitter_copy->tail.scratch.cyclone.offset) * 0x40;
    object = allocate_flagged_object_node(0x312);
    if (object != 0) {
        object->update_callback = advance_cyclone_bobbing_effect;
        register_node(object, project_sprite_chain);
        render = object->sprite;
        render->animation_resource = source_copy->animation_resource;
        render->scale_y = 0x800;
        render->scale_x = 0x800;
        render->color.word = 0x00808080;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= 0x20;
        select_sprite_entry(render, 0x47, 0);
        transform = object->position;
        motion_data = NODE_BODY(object);
        motion_data->path = *position_data;
        position_offset.vz = 0;
        position_offset.vy = 0;
        position_offset.vx = 0;
        if (resolve_record_orientation_or_fallback(source_copy->source, source_copy, &position_offset, 1) != 0) {
            motion_data->path.x.w.i += position_offset.vx;
            transform->x.w.i = motion_data->path.x.w.i;
            motion_data->path.y.w.i += position_offset.vy;
            transform->y.w.i = motion_data->path.y.w.i;
            motion_data->path.z.w.i += position_offset.vz;
            transform->z.w.i = motion_data->path.z.w.i;
        }
        motion_data->path.velocity_x.v = ((target_position.x.v)
            - motion_data->path.x.v) / 0x20;
        motion_data->path.velocity_y.v = ((target_position.y.v)
            - motion_data->path.y.v) / 0x20;
        result = object;
        return result;
    }
    if (position_data || sprite) {
        return 0;
    }
    else {
        return 0;
    }
}
