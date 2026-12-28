#include "common.h"
#include "town/player.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "engine/node.h"
#include "town/player/motion.h"

#include "town/player/initialize_record_with_handler_table_api.h"
#include "shared/sprite_frame_state.h"

/* Registers the player for drawing with overlays if that is not done yet, sets the motion number of the slot to 0 and
 * lets the player stand. */
void restore_player_drawing_and_stand(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    register_node_if_unregistered(player, draw_player_with_terrain_overlay);
    object_index_slots[player->slot].motion_id = 0;
    stand_player_and_schedule_mode_dispatch(player, position, sprite);
}
