#include "common.h"
#include "town/player/record.h"
#include "shared/vector.h"
#include "town.h"
#include "town/player/action_initializers.h"
#include "town/player/position.h"
#include "town/scene/collision.h"

/*
 * Moves each coordinate halfway toward the linked actor position and starts
 * init_linked_position_action when the countdown becomes negative.
 */
void approach_linked_position_until_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                            struct SpriteFrameState *sprite) {
    position->x.v = (town_actor_control.collider.head.selected->position->x.v + position->x.v) / 2;
    position->y.v = (town_actor_control.collider.head.selected->position->y.v + position->y.v) / 2;
    position->z.v = (town_actor_control.collider.head.selected->position->z.v + position->z.v) / 2;

    if (--player->timer < 0) {
        init_linked_position_action(player, position, sprite);
    }
}
