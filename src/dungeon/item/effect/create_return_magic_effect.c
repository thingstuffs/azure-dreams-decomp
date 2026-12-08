#include "shared/object_node.h"
#include "dungeon/item.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/item/effect.h"

typedef struct {
    u8 pad00[0x10];
    void *field10;
    u8 pad14[0x0C];
    ActorRecord *field20;
} S_800BD51C_node;

/* Create an object holding the actor record and increment the global object count. */
void *create_return_magic_effect(ActorRecord *actor) {
    S_800BD51C_node *object;

    object = (S_800BD51C_node *)allocate_flagged_object_node(2);
    if (object != 0) {
        object->field10 = update_return_magic_sacrifice;
        object->field20 = actor;
        g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    }
    return object;
}
