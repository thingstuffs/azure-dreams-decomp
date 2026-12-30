#include "common.h"
#include "town/player/record.h"
#include "shared/position_views.h"
#include "shared/vector.h"
#include "town/player/position.h"
#include "town/scene/collision.h"
#include "town/player/action_initializers.h"
#include "shared/sprite_frame_state.h"

/* Copy source coordinates, decrement the counter, and call the handler when it becomes negative. */
void follow_linked_position_until_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    position->x.v = town_actor_control.collider.head.selected->position->x.v;
    position->y.v = town_actor_control.collider.head.selected->position->y.v;
    position->z.v = town_actor_control.collider.head.selected->position->z.v;
    player->timer--;
    if (player->timer < 0) {
        start_player_approach_to_move_target(player, position, sprite);
    }
}
