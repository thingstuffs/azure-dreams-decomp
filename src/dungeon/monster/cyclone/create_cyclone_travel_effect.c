#include "dungeon/monster/cyclone.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "engine/scene.h"
#include "dungeon/monster/cyclone/bobbing_motion.h"
#include "shared/direction.h"
#include "dungeon/level/movement_limits.h"

/* Creates the translucent sprite that travels from Cyclone forward, half a tile beyond the stored offset, in 32
 * ticks. */
ObjectNodeHeader *create_cyclone_travel_effect(ActorRecord *actor, ObjectPosition *start_pos,
                                               SpriteFrameState *source_sprite) {
    ObjectPosition target_pos;
    SVECTOR source_offset;
    u16 facing;
    s32 direction_index;
    s16 axis_step;
    CycloneBobbingMotionBody *motion;
    ObjectNodeHeader *object;
    ObjectPosition *child_pos;
    SpriteFrameState *render;

    facing = actor->creature.facing;
    target_pos = *start_pos;
    direction_index = FACING_DIRECTION(facing);

    axis_step = dir_step_x[direction_index];
    target_pos.x.w.i +=
        (axis_step * actor->tail.scratch.cyclone.offset * TILE_SIZE) +
        (axis_step * (TILE_SIZE / 2));

    axis_step = dir_step_y[direction_index];
    target_pos.y.w.i +=
        (axis_step * actor->tail.scratch.cyclone.offset * TILE_SIZE) +
        (axis_step * (TILE_SIZE / 2));

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_cyclone_bobbing_effect;
        register_node(object, project_sprite_chain);

        render = object->sprite;
        render->animation_resource = source_sprite->animation_resource;
        render->scale_x = render->scale_y = ONE / 2;
        render->color.word = COLOR_NEUTRAL;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= BLEND_ADD;
        select_sprite_entry(render, 0x47, 0);

        child_pos = object->position;
        motion = NODE_BODY(object);
        motion->path = *start_pos;

        source_offset.vx = source_offset.vy = source_offset.vz = 0;
        if (get_sprite_attachment_offset(source_sprite->source, source_sprite, &source_offset, 1) != NULL) {
            motion->path.x.w.i += source_offset.vx;
            child_pos->x.w.i = motion->path.x.w.i;
            motion->path.y.w.i += source_offset.vy;
            child_pos->y.w.i = motion->path.y.w.i;
            motion->path.z.w.i += source_offset.vz;
            child_pos->z.w.i = motion->path.z.w.i;
        }

        motion->path.velocity_x.v =
            (target_pos.x.v - motion->path.x.v) / 0x20;
        motion->path.velocity_y.v =
            (target_pos.y.v - motion->path.y.v) / 0x20;

        return object;
    }

    return NULL;
}
