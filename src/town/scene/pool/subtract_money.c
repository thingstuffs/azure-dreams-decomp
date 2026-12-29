#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



void subtract_money(s32 amount) {
    GameState *game;

    game = town_scene_root->town_state;
    game->town_money -= amount;
}
