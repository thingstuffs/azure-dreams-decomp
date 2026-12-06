#include "common.h"
#include "town/shop/state.h"
#include "town/scene/collision.h"
#include "shared/town_object.h"
#include "town/player/selection_object_action_g00534.h"

/*
 * Walks town_actor_control.collider through its circular sentinel and counts links of type four whose state
 * differs from -1.
 */
s32 count_live_item_links(void)
{
    SceneCollider *link = town_actor_control.collider.head.next;
    s32 count = 0;

    if (link != &town_actor_control.collider.head) {
        s32 type = 4;
        s32 state = -1;
        SceneCollider *sentinel = &town_actor_control.collider.head;

        do {
            /* A ring member's body continues as its town object. */
            if (link->mode == type && ((TownObjectRecord *)link)->state_index != state) {
                count++;
            }
            link = link->next;
        } while (link != sentinel);
    }

    return count;
}
