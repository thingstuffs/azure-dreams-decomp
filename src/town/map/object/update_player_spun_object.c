#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/position_views.h"
#include "shared/entity_objects.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "town/map/object.h"
#include "town/menu.h"
#include "shared/direction.h"

/* Deactivate the object when triggered; otherwise update its spin from nearby motion and advance rotation. */
void update_player_spun_object(TownObjectRecord *object, ObjectPosition *origin, LitMeshSprite *mesh) {
    TownSpawnEntry *spawn_entry;
    ObjectPosition *reference_position;
    s32 dx;
    s32 origin_x_or_player_y_gap;
    s32 near_x;
    s32 speed_sq;
    s32 spin_speed_or_origin_y;
    s32 raw_speed;
    s32 angle_step;
    s32 raw_angle;

    if (classify_object_by_spawn_flags_and_window(object, origin) != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    raw_speed = (u16)object->work_66;
    spin_speed_or_origin_y = object->work_66;
    if (spin_speed_or_origin_y >= 0x100) {
        object->work_66 = raw_speed - 0x20;
    } else {
        if (spin_speed_or_origin_y >= 0x10) {
            object->work_66 = raw_speed - 0x10;
        } else {
            object->work_66 = 0;
        }
    }
    reference_position = &view_reference_entity;
    dx = reference_position->x.w.i;
    origin_x_or_player_y_gap = origin->x.w.i;
    spin_speed_or_origin_y = origin->y.w.i;
    dx -= origin_x_or_player_y_gap;
    dx = abs(dx);
    dx = (s16)dx;
    origin_x_or_player_y_gap = reference_position->y.w.i;
    near_x = dx < 0x81;
    origin_x_or_player_y_gap -= spin_speed_or_origin_y;
    origin_x_or_player_y_gap = abs(origin_x_or_player_y_gap);

    if (near_x && ((s16)origin_x_or_player_y_gap < 0x81)) {
        speed_sq = (reference_position->velocity_x.w.i * reference_position->velocity_x.w.i) +
                   (reference_position->velocity_y.w.i * reference_position->velocity_y.w.i);
        object->work_66 += (s32)(speed_sq + ((u32)speed_sq >> 31)) >> 1;
    }

    if (object->work_66 >= 0x601) {
        object->work_66 = 0x600;
    }

    angle_step = (u16)object->work_66 + 0x80;
    mesh->rotation[2] += angle_step;
    raw_angle = (u16)mesh->rotation[2];
    mesh->rotation[2] = raw_angle & ANGLE_MASK;
}
