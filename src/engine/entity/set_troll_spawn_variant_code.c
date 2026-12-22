#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "shared/entity.h"
#include "engine/entity.h"
#include "dungeon/monster/troll.h"
#include "shared/monster_ids.h"

/* entity_spawn_variant_code is a one-byte code. */

/* Maps the swords TROLL_SWORD_THIRD and TROLL_SWORD_SECOND of MONSTER_TROLL entities
 * to global codes 0xF and 0xA. */
void set_troll_spawn_variant_code(ActorRecord *entity)
{
    if (entity->species == MONSTER_TROLL) {
        u8 mode = entity->carried_item.subtype;
        if (mode == TROLL_SWORD_THIRD) {
            entity_spawn_variant_code = 0xF;
        } else if (mode == TROLL_SWORD_SECOND) {
            entity_spawn_variant_code = 0xA;
        }
    }
}
