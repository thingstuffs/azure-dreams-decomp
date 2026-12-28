#include "shared/object_node.h"
#include "dungeon/item.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/effect.h"

/* Creates the Return Magic sacrifice effect for the actor and counts a pending action. Returns the object, or NULL. */
void *create_return_magic_effect(ActorRecord *actor) {
    ObjectNodeHeader *object;
    ReturnMagicEffectBody *body;

    object = allocate_flagged_object_node(NODE_SPRITE);
    if (object != 0) {
        object->update_callback = update_return_magic_sacrifice;
        body = NODE_BODY(object);
        body->actor = actor;
        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    }
    return object;
}
