#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/item/effect.h"

/* Create the linked fade effect on Ghosh and start a countdown of 60. Return 1, or 0 if the effect cannot be
 * created. */
s32 start_actor_fade_effect(void) {
    ObjectNodeHeader *fade_node;
    ObjectNodeHeader *source = ghosh_actor_node;
    ActorRecord *actor;

    actor = NODE_BODY(source);
    fade_node = create_return_magic_ascent_effect(source);
    actor->action_data.nodes[0] = fade_node;
    if (fade_node == NULL) {
        return 0;
    }
    actor->tail.scratch.ghosh.return_effect_active = GHOSH_RETURN_ACTIVE;
    actor->tail.scratch.ghosh.return_ticks_left = 60;
    return 1;
}
