#include "engine/message/data.h"
#include "engine/message.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "shared/town_person_ids.h"
#include "town/person.h"
#include "town/player/record.h"

/* Stores the facing of the object in a slot in script variable zero, unless a motion request is active. */
static __inline__ void store_facing(ScriptController *controller, int slot) {
    if (object_index_slots[slot].active == 0) {
        ObjectNodeHeader *node = object_index_slots[slot].node;

        if (node != NULL) {
            TownPlayerRecord *player = NODE_BODY(node);
            controller->script_data.variables[0] = map_angle_to_cardinal_direction(player->facing);
        }
    }
}
/* Store the player's facing direction in script variable zero. */
void player_now_ang_get(void) {
    store_facing(&runtime_script_state, TOWN_PERSON_PLAYER);
}
