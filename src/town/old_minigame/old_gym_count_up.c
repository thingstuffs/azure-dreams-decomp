#include "common.h"
#include "town/scene/resource.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/minigame.h"

/* Increment the record counter and pass it to the resource handler. */
void old_gym_count_up(GymTimerBody *body) {
    u16 counter;

    counter = ++body->update_count;
    func_8003B0B8(gym_timer_format, (s16)counter);
}
