#include "shared/town_handler.h"
#include "common.h"
struct TownPlayerRecord;

#include "town/player/action_initializers.h"
#include "town/player.h"
#include "town/scene/collision.h"

/* Begin carrying if the player already has a carried object or the adjacent lookup returns 2. Otherwise start
 * standing. */
void begin_town_actor_interaction(TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    SceneCollider *cached_entry;
    s32 action_result;

    cached_entry = actor->carried_object;
    if (cached_entry != NULL) {
        town_actor_control.collider.head.selected = cached_entry;
        town_actor_control.collider.selected_face = CONTACT_MIN_Z;
        begin_town_player_carry(actor, position, sprite);
    } else {
        action_result = select_adjacent_source_entry(actor, &town_actor_control.collider);
        if (action_result != ADJACENT_NONE) {
            if (action_result == ADJACENT_OVERHEAD) {
                begin_town_player_carry(actor, position, sprite);
            } else {
                start_player_standing(actor, position, sprite);
            }
        } else {
            start_player_standing(actor, position, sprite);
        }
    }
}
