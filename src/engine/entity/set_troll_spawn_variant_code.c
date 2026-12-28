#include "shared/item_ids.h"
#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "shared/entity.h"
#include "engine/entity.h"
#include "dungeon/monster/troll.h"
#include "shared/monster_ids.h"

/* entity_spawn_variant_code is a one-byte code. */

/* Maps the swords ITEM_TROLL_SWORD and ITEM_BOW_GUN of MONSTER_TROLL entities
 * to global codes 0xF and 0xA. */
void set_troll_spawn_variant_code(ActorRecord *entity)
{
    if (entity->creature.species == MONSTER_TROLL) {
        u8 mode = entity->creature.carried_item.subtype;
        if (mode == ITEM_TROLL_SWORD) {
            entity_spawn_variant_code = 0xF;
        } else if (mode == ITEM_BOW_GUN) {
            entity_spawn_variant_code = 0xA;
        }
    }
}
