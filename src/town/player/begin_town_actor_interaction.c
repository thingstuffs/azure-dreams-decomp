#include "shared/town_handler.h"
#include "common.h"
struct TownPlayerRecord;

#include "town/player/action_initializers.h"
#include "town/player.h"
#include "town/scene/collision.h"

/* Dispatch the actor's action using its cached entry or the entry lookup result. */
void begin_town_actor_interaction(TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    SceneCollider *cached_entry;
    s32 action_result;

    cached_entry = actor->carried_object;
    if (cached_entry != 0) {
        town_actor_control.collider.head.selected = cached_entry;
        town_actor_control.collider.selected_face = 0;
        begin_town_player_carry(actor, position, sprite);
    } else {
        action_result = select_adjacent_source_entry(actor, &town_actor_control.collider);
        if (action_result != 0) {
            if (action_result == 2) {
                begin_town_player_carry(actor, position, sprite);
            } else {
                start_player_standing(actor, position, sprite);
            }
        } else {
            start_player_standing(actor, position, sprite);
        }
    }
}
