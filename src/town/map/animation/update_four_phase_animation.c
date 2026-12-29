#include "common.h"
#include "town/map/animation.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/menu.h"

/* Animates the white points effect in four repeating phases of 64 updates; if the bounds check fails, deactivates its
 * spawn entry and marks it for removal. */
void update_four_phase_animation(TownObjectRecord *object, ObjectPosition *position) {
    TownSpawnEntry *spawn_entry;
    s32 phase;
    s16 phase_ticks;
    s32 quarter_ticks;
    s8 radius_bias;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != 0) {
            spawn_entry->active = 0;
        }
        NODE_MARK_REMOVE(object);
        return;
    }

    phase_ticks = (u16)object->timer + 1;
    phase = object->phase;
    object->timer = phase_ticks;
    switch (phase) {
    case WHITE_POINTS_EXPAND_RISE:
        quarter_ticks = phase_ticks / 4;
        object->work_66 = quarter_ticks * 3;
        radius_bias = object->timer / 2;
        object->work_97 = radius_bias;
        if (object->timer < 0x40) {
            break;
        }
        object->timer = 0;
        object->phase++;
        break;
    case WHITE_POINTS_WIDE_FALL:
    {
        s32 inner_phase_ticks;

        inner_phase_ticks = phase_ticks / 4;
        object->work_66 = 0x30 - inner_phase_ticks * 3;
        object->work_97 = 0x20;
        if (object->timer >= 0x40) {
            object->timer = 0;
            object->phase++;
        }
        break;
    }
    case WHITE_POINTS_CONTRACT_RISE:
    {
        s32 half_ticks;

        quarter_ticks = phase_ticks / 4;
        object->work_66 = quarter_ticks * 3;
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
    case WHITE_POINTS_NARROW_FALL:
    {
        s32 inner_phase_ticks;

        inner_phase_ticks = phase_ticks / 4;
        object->work_66 = 0x30 - inner_phase_ticks * 3;
        object->work_97 = 0;
        if (object->timer < 0x40) {
            break;
        }
        object->timer = 0;
        object->phase = WHITE_POINTS_EXPAND_RISE;
        break;
    }
    default:
        break;
    }
}
