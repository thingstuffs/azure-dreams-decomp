#include "common.h"
#include "town/map/animation.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/menu.h"

/* Updates a four-phase animation and clears its activity flag on completion. */
void update_four_phase_animation(TownObjectRecord *object, ObjectPosition *context) {
    TownSpawnEntry *spawn_entry;
    s32 phase;
    s32 phase_ticks;
    s32 quarter_ticks;
    s8 radius_bias;

    if (classify_object_against_bounds(object, context) != 0) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        return;
    }

    phase_ticks = (u16)object->timer + 1;
    phase = object->phase;
    object->timer = phase_ticks;
    switch (phase) {
    case 0:
        quarter_ticks = (s16)phase_ticks / 4;
        object->unk_66 = quarter_ticks * 3;
        radius_bias = object->timer / 2;
        object->work_97 = radius_bias;
        if (object->timer < 0x40) {
            break;
        }
        object->timer = 0;
        object->phase++;
        break;
    case 1:
    {
        s32 inner_phase_ticks;

        inner_phase_ticks = (s16)phase_ticks / 4;
        object->unk_66 = 0x30 - inner_phase_ticks * 3;
        object->work_97 = 0x20;
        if (object->timer >= 0x40) {
            object->timer = 0;
            object->phase++;
        }
        break;
    }
    case 2:
    {
        s32 half_ticks;

        quarter_ticks = (s16)phase_ticks / 4;
        object->unk_66 = quarter_ticks * 3;
        half_ticks = object->timer / 2;
        radius_bias = 0x20 - half_ticks;
        object->work_97 = radius_bias;
        if (object->timer < 0x40) {
            break;
        }
        object->timer = 0;
        object->phase++;
        break;
    }
    case 3:
    {
        s32 inner_phase_ticks;

        inner_phase_ticks = (s16)phase_ticks / 4;
        object->unk_66 = 0x30 - inner_phase_ticks * 3;
        object->work_97 = 0;
        if (object->timer < 0x40) {
            break;
        }
        object->timer = 0;
        object->phase = 0;
        break;
    }
    default:
        break;
    }
}
