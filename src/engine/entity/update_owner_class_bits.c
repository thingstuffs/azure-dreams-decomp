#include "common.h"
#include "engine/entity.h"
#include "shared/entity.h"

#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/monster_ids.h"


/* For species from Dragon to Maximum, picks the palette of the actor's sprite by the actor's class. */
void set_monster_sprite_clut_by_class(ActorRecord *entity)
{
    u8 type_id = entity->creature.species;

    if (type_id >= MONSTER_DRAGON && type_id <= MONSTER_MAXIMUM) {
        SpriteFrameState *sprite = NODE_HEADER(entity)->sprite;
        s32 clut_base = sprite->clut & CLUT_Y_MASK;

        sprite->clut = clut_base + (get_entity_class(entity) << 2);
    }
}
