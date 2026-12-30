#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/scene/progress_data.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"

/* Saves payment as the progress step and adds twice it, plus one, to the total progress value. */
void store_fountain_payment_and_advance_progress(s32 payment) {
    TownResourceContext *root;
    TownProgressEntry *entries;
    s32 counter;

    root = town_scene_root;
    entries = root->event_data;
    counter = entries[TOWN_PROGRESS_TOTAL_ENTRY].progress.value;
    fountain_payment = payment;
    counter++;
    counter += payment * 2;
    entries[TOWN_PROGRESS_TOTAL_ENTRY].progress.value = counter;
}
