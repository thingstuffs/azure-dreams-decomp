/* Run the two callback lists of the town: before and after its sound selection is loaded. */
#include "common.h"
#include "slus.h"
#include "engine/scene.h"
#include "slus/data.h"

/* Calls run_deferred_callbacks with & town_callbacks_before_sound. */
void run_town_callbacks_before_sound(void) {
    run_deferred_callbacks(&town_callbacks_before_sound);
}

/* Calls run_deferred_callbacks with town_callbacks_after_sound. */
void run_town_callbacks_after_sound(void) {
    run_deferred_callbacks(&town_callbacks_after_sound);
}
