#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/scene/event_buffer_data.h"
#include "town/data.h"



/* Pick one of two global records by the selector. */
void *select_record_by_mode(TownObjectSet *unused_a, s32 unused_b, s32 selector) {
    if (selector == 1) {
        return &scene_mode_one_record;
        }
        return scene_event_buffer;
    }
