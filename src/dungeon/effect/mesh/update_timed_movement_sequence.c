#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "shared/direction.h"



/* Advance the entity timers and dispatch its movement and state updates. */
void update_timed_movement_sequence(InterpolatedLineBody *entity)
{
    s32 state;

    entity->spell->line_activity++;
    state = entity->phase; entity->elapsed_ticks++;
    switch (state) {
    case 0:
        func_800257B8();
        func_800257B8();
        primary_actor_record->facing -= ANGLE_STEP;
        if (entity->elapsed_ticks < 8) {
            break;
        }
        entity->elapsed_ticks = 0; entity->phase++;
        break;

    case 1:
        func_800257B8();
        func_800257B8();
        entity->origin.x.v += entity->step_x;
        entity->origin.y.v += entity->step_y;
        entity->origin.z.v += entity->step_z;
        if (entity->elapsed_ticks < 12) {
            break;
        }
        entity->elapsed_ticks = 0; entity->phase++;
        break;

    case 2:
        func_800257B8();
        func_800257B8();
        if (entity->elapsed_ticks < 4) {
            break;
        }
        entity->elapsed_ticks = 0; entity->phase++;
        break;

    case 3:
        if (entity->elapsed_ticks < 8) {
            break;
        }
            entity->elapsed_ticks = 0; entity->phase++;
        break;

    case 4:
        NODE_MARK_REMOVE(entity);
        break;
    }
}
