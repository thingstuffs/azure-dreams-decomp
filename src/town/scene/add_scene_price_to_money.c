#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/data.h"

/* Adds the global increment to the current state's accumulator. */
void add_scene_price_to_money(void) {
    GameState *state;

    state = town_scene_root->town_state;
    state->town_money += scene_price;
}
