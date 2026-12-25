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
#include "dungeon/level/movement_limits.h"

/* Create a render object and initialize its position and motion toward a directional target. */
void *create_directional_target_object(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite)
{
    ObjectPosition target_position;
    SVECTOR position_offset;
    u16 direction_flags;
    s32 direction_index;
    CycloneBobbingMotionBody *motion_data;
    ObjectNodeHeader * object;
    ObjectPosition *transform;
    SpriteFrameState *render;
    void *result;
    direction_flags = actor->facing;
    target_position = *position;
    direction_index = FACING_DIRECTION(direction_flags);
    target_position.x.w.i += (dir_step_x[direction_index]
        * actor->tail.scratch.cyclone.offset) * TILE_SIZE;
    target_position.y.w.i += (dir_step_y[direction_index] * actor->tail.scratch.cyclone.offset) * TILE_SIZE;
    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (object != 0) {
        object->update_callback = advance_cyclone_bobbing_effect;
        register_node(object, project_sprite_chain);
        render = object->sprite;
        render->animation_resource = sprite->animation_resource;
        render->scale_x = render->scale_y = ONE / 2;
        render->color.word = COLOR_NEUTRAL;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= BLEND_ADD;
        select_sprite_entry(render, 0x47, 0);
        transform = object->position;
        motion_data = NODE_BODY(object);
        motion_data->path = *position;
        position_offset.vx = position_offset.vy = position_offset.vz = 0;
        if (resolve_record_orientation_or_fallback(sprite->source, sprite, &position_offset, 1) != 0) {
            motion_data->path.x.w.i += position_offset.vx;
            transform->x.w.i = motion_data->path.x.w.i;
            motion_data->path.y.w.i += position_offset.vy;
            transform->y.w.i = motion_data->path.y.w.i;
            motion_data->path.z.w.i += position_offset.vz;
            transform->z.w.i = motion_data->path.z.w.i;
        }
        motion_data->path.velocity_x.v = (target_position.x.v
            - motion_data->path.x.v) / 0x20;
        motion_data->path.velocity_y.v = (target_position.y.v
            - motion_data->path.y.v) / 0x20;
        result = object;
        return result;
    }
    if (position || sprite) {
        return 0;
    }
    else {
        return 0;
    }
}
