#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/item_ids.h"
#include "shared/object_flags.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/player.h"
#include "shared/direction.h"

/* In phase 0 keeps the effect just ahead of the Kewne of Beldo's scene; in phase 3 equips the player with the
 * script's sword and removes the effect. */
void update_scripted_sword_and_equip_player(ActionOffsetObjectBody *action, ObjectPosition *position) {
    ObjectNodeHeader *object = beldo_script_node;
    ObjectPosition *object_position = object->position;
    ActorRecord *actor = NODE_BODY(object);

    if (action->phase == SWORD_FOLLOW_KEWNE) {
        s16 *direction_offsets = beldo_large_direction_offsets;

        position->x.v = object_position->x.v;
        position->y.v = object_position->y.v;
        position->z.v = object_position->z.v;
        position->x.w.i +=
            direction_offsets[FACING_DIRECTION(actor->creature.facing) * 2] * 6;
        position->y.w.i +=
            direction_offsets[FACING_DIRECTION(actor->creature.facing) * 2 + 1] * 6;
    }

    if (action->phase == SWORD_EQUIP_PLAYER) {
        DungeonItemEntry *sword;

        beldo_script_equip_item_record.subtype = ITEM_SERAPHIM_SWORD_SCRIPTED;
        sword = &beldo_script_equip_item_record;
        sword->kind = ITEM_KIND_SWORD;
        sword->amount = 0;
        sword->flags = 0;
        equip_or_remove_weapon(&dungeon_player_actor->actor, sword);
        NODE_MARK_REMOVE(action);
    }
}
