#include "dungeon/actor/motion.h"
#include "dungeon/actor/position.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "sdk/libgte.h"
#include "dungeon/level/movement_limits.h"

#define FUSION_TRAIL_LAST_SAMPLE 1

/* Updates position history, motion and shading, and flags objects whose positions have settled. */
void update_position_history_and_shading(LinkedGraphicTrailBody *obj, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    ObjectNodeHeader *linked_obj;
    LinkedGraphicTrailBody *linked_data;
    SpriteFrameState *reference_sprite;
    s16 *x_adjust;
    s16 *y_adjust;
    s32 history_index;
    s32 direction;
    u8 shade;
    SpriteFrameState *followed_sprite;
    s16 raw_shade;
    s16 linked_shade;
    s32 dest_tile_origin;
    u16 y_or_final_z;
    s32 previous_z;
    s32 current_z;
    s16 z;
    s32 x_target;
    s32 x_origin;
    s32 y_target;
    s32 y_origin;

    obj->previous.x.w.i = obj->history[FUSION_TRAIL_LAST_SAMPLE].x;
    obj->previous.y.w.i = obj->history[FUSION_TRAIL_LAST_SAMPLE].y;
    obj->previous.z.w.i = obj->history[FUSION_TRAIL_LAST_SAMPLE].z;

    for (history_index = FUSION_TRAIL_LAST_SAMPLE; history_index > 0; history_index--) {
        obj->history[history_index].x = obj->history[history_index - 1].x;
        obj->history[history_index].y = obj->history[history_index - 1].y;
        obj->history[history_index].z = obj->history[history_index - 1].z;
    }

    y_or_final_z = obj->position.y.w.i;
    z = obj->position.z.w.i;
    obj->history[0].x = obj->position.x.w.i;
    linked_obj = obj->follow;
    obj->history[0].y = y_or_final_z;
    obj->history[0].z = z;

    if (linked_obj == NULL) {
        switch (obj->state) {
        case FUSION_TRAIL_MOVE:
            direction = NEAREST_DIRECTION(-g_game_work.view.camera_rotation.parts.viewAngle + ANGLE_QUARTER_TURN);
            reference_sprite = &reference_tile_object;
            x_adjust = &dir_step_x[direction];

            x_target = (reference_sprite->tile_x + *x_adjust) << TILE_SHIFT;
            x_origin = obj->position.x.w.i - TILE_CENTER_OFFSET;
            obj->position.x.w.i += (x_target - x_origin) / obj->timer;
            y_adjust = &dir_step_y[direction];

            y_target = (reference_sprite->tile_y + *y_adjust) << TILE_SHIFT;
            y_origin = obj->position.y.w.i - TILE_CENTER_OFFSET;
            obj->position.y.w.i += (y_target - y_origin) / obj->timer;
            obj->position.z.v +=
                (view_reference_entity.z.v - (rsin(obj->timer * 42) << 12) - obj->position.z.v) / obj->timer;

            if (obj->brightness < COLOR_NEUTRAL_LEVEL) {
                obj->brightness += 0x10;
            }
            shade = obj->brightness;
            sprite->color.c.g = shade;
            sprite->color.c.b = shade;
            sprite->color.c.r = shade;

            obj->timer--;
            if (obj->timer <= 0) {
                dest_tile_origin = (reference_sprite->tile_x + *x_adjust) << TILE_SHIFT;
                obj->position.x.w.i = dest_tile_origin + TILE_SIZE / 2;
                dest_tile_origin = (reference_sprite->tile_y + *y_adjust) << TILE_SHIFT;
                obj->position.y.w.i = dest_tile_origin + TILE_SIZE / 2;
                y_or_final_z = view_reference_entity.z.w.i;
                obj->state++;
                obj->position.z.w.i = y_or_final_z;
            }
            break;
        case FUSION_TRAIL_SETTLE:
            if (obj->previous.x.w.i == obj->position.x.w.i && obj->previous.y.w.i == obj->position.y.w.i) {
                previous_z = obj->previous.z.w.i;
                current_z = obj->position.z.w.i;
                if (previous_z == current_z) {
                    NODE_MARK_REMOVE(obj);
                    return;
                }
            }
            break;
        }
    } else {
        linked_data = NODE_BODY(linked_obj);
        obj->position.x.w.i = linked_data->history[FUSION_TRAIL_LAST_SAMPLE].x;
        obj->position.y.w.i = linked_data->history[FUSION_TRAIL_LAST_SAMPLE].y;
        z = linked_data->history[FUSION_TRAIL_LAST_SAMPLE].z;
        obj->position.z.w.i = z;

        if (obj->state == FUSION_TRAIL_MOVE) {
            followed_sprite = obj->follow->sprite;
            raw_shade = followed_sprite->color.c.r - obj->shade_offset * 8;
            linked_shade = raw_shade;
            if (raw_shade < 0) {
                linked_shade = 0;
            }
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = linked_shade;

            obj->timer--;
            if (obj->timer <= 0) {
                obj->state++;
            }
        } else if (obj->previous.x.w.i == obj->position.x.w.i && obj->previous.y.w.i == obj->position.y.w.i) {
            previous_z = obj->previous.z.w.i;
            current_z = z;
            if (previous_z == current_z) {
                NODE_MARK_REMOVE(obj);
                return;
            }
        }
    }
    position->x.w.i = obj->previous.x.w.i;
    position->y.w.i = obj->previous.y.w.i;
    position->z.w.i = obj->previous.z.w.i;
    position->velocity_x.w.i = obj->position.x.w.i;
    position->velocity_y.w.i = obj->position.y.w.i;
    position->velocity_z.w.i = obj->position.z.w.i;
    obj->ticks++;
}
