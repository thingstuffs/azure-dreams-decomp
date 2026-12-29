#include "common.h"

#include "engine/object.h"
#include "engine/scene.h"
#include "slus/data.h"
#include "town/shop.h"

typedef struct InputRecord InputRecord;

/* Change to the tertiary map for the player's current home rank. */
void change_map_by_home_rank_tertiary(void) {
    change_map(home_rank_tertiary_map_table[get_player_homerank()]);
}
