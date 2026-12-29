#include "common.h"
#include "shared/object_flags.h"
#include "town/map/effect.h"
#include "shared/object_node.h"
#include "shared/dungeon_delay_views.h"
#include "engine/node.h"
#include "sdk/libgte.h"
#include "town/map.h"
#include "town/scene/object.h"
#include "town/scene/list_setup.h"
#include "town/data.h"
#include "shared/direction.h"


/* Bounces the object up while the parent's angle is in its sector, then in shrinking hops; removes it once its spawn
 * entry is inactive. */
void update_angle_driven_offset(TownObjectRecord *object, ObjectPosition *position)
{
    s16 angle;
    s16 decay_angle;
    s32 sector;
    s32 phase_value;

    if (object->spawn_entry->active == 0) {
        unlink_scene_list_node(object);
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    angle = object->parent->work_66;
    sector = angle / ANGLE_STEP;
    if ((s8)(sector % MAP_PARTICLE_PART_COUNT) == object->work_97) {
        phase_value = rsin((angle % ANGLE_STEP) * 2);
        position->z.v = -((phase_value >> 4) * 0x1E00);
        object->work_66 = 30;
        return;
    }

    if (object->work_66 != 0) {
        s32 offset;
        s32 amplitude;

        object->work_66 -= 3;
        decay_angle = object->parent->work_66;
        amplitude = ((rcos((decay_angle % ANGLE_STEP) * 0x18) >> 4)
                     * object->work_66) << 8;
        offset = -amplitude;

        position->z.v = offset;
        if (offset > 0) {
            position->z.v = amplitude;
            return;
        }
    } else {
        position->z.v = 0;
    }
}
