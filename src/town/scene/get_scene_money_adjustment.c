#include "common.h"

extern u32 scene_money_adjustment;

/* Returns the current value of scene_money_adjustment. */
u32 get_scene_money_adjustment(void) {
    return scene_money_adjustment;
}
