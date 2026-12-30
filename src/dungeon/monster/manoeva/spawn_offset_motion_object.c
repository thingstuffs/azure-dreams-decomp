#include "engine/scene.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/monster/manoeva/offset_motion_object.h"
#include "engine/graphics.h"
#include "engine/node/allocation.h"

/* Creates an object at a source position offset and sets its orientation from the parent. */
void spawn_offset_motion_object(ActorRecord *parent_data, ObjectPosition *origin, SpriteFrameState *source_sprite,
                                s16 attachment_id) {
    void *allocation_head_address;
    ObjectNodeHeader **allocation_head;
    SVECTOR position_offset;
    u16 angle;
    s32 direction_index;
    ObjectPosition *coords;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    OffsetMotionObjectBody *motion;
    void *body_storage;

    if (get_sprite_attachment_offset(source_sprite->source, source_sprite, &position_offset, attachment_id) != NULL) {
        allocation_head_address = NODE_HEADER(parent_data);
        allocation_head = allocation_head_address;
        object = alloc_list_node(NODE_ANIMATION | NODE_EVICTABLE, allocation_head);
        if ((object != NULL) &&
            ((body_storage = NODE_BODY(object),
              motion = body_storage,
              sprite = object->sprite,
              coords = object->position,
              object->update_callback = &update_offset_motion_object,
              sprite->scale_y = 0x400,
              sprite->scale_x = 0x400,
              sprite->color.word = COLOR_NEUTRAL,
              sprite->animation_resource = source_sprite->animation_resource,
              coords->x.w.i = origin->x.w.i + position_offset.vx,
              coords->y.w.i = origin->y.w.i + position_offset.vy,
              coords->z.w.i = origin->z.w.i + position_offset.vz,
              direction_index = FACING_DIRECTION(parent_data->creature.facing),
              coords->velocity_x.w.i = dir_step_x[direction_index],
              coords->velocity_y.w.i = dir_step_y[direction_index],
              motion->remaining_ticks = 16,
              motion->facing_source = &parent_data->creature.facing,
              select_sprite_entry(sprite, MANOEVA_OFFSET_GROUP, 0),
              register_node(object, &draw_linked_record_chain),
              angle = (VIEW_DIRECTION(*motion->facing_source) + DIRECTION_QUARTER_TURN) << DIRECTION_SHIFT,
              sprite->angle_y = angle,
              angle == ANGLE_QUARTER_TURN) ||
             (angle == 3 * ANGLE_QUARTER_TURN))) {
            sprite->angle_y = angle + ANGLE_STEP / 2;
        }
    }
}
