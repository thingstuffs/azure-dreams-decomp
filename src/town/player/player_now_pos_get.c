#include "shared/town_person_ids.h"
#include "common.h"
#include "town/person.h"
#include "town/player.h"

/* player_now_pos_get: put the player's position in script variables 1 to 3. */
void player_now_pos_get(void) {
    anyone_now_pos_get(TOWN_PERSON_PLAYER);
}
