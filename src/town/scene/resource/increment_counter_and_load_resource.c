#include "common.h"
#include "town/scene/resource.h"
#include "town/devkit/old_minigame_imports.h"

/* Increment the record counter and pass it to the resource handler. */
void increment_counter_and_load_resource(GymTimerBody *record) {
    u16 counter;

    counter = record->counter + 1;
    record->counter = counter;
    func_8003B0B8(gym_timer_format, (s16)counter);
}

/* MECHANISM: Declaring gym_timer_format as an extern array keeps its address relocatable,
   so gcc emits the lui/addiu after the increment and store instead of holding arg0.
   The ra-only 0x18 frame and the lhu latency nop then fall out naturally. */
