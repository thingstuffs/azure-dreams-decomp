#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "shared/entity.h"
#include "engine/entity.h"

/* entity_spawn_variant_code is a one-byte code. */

/* Maps modes 0xD and 0xF of type 0x16 entities to global codes 0xF and 0xA. */
void set_troll_spawn_variant_code(ActorRecord *entity)
{
    if (entity->species == 0x16) {
        u8 mode = entity->carried_item.subtype;
        if (mode == 0xD) {
            entity_spawn_variant_code = 0xF;
        } else if (mode == 0xF) {
            entity_spawn_variant_code = 0xA;
        }
    }
}
