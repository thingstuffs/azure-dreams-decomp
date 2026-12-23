#include "common.h"
#include "engine/entity.h"
#include "shared/entity.h"

#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"


/* Update the owner's status word for entities with type IDs from 3 through 45. */
void update_owner_class_bits(ActorRecord *entity)
{
    u8 type_id = entity->species;

    if (type_id >= 3 && type_id <= 0x2D) {
        SpriteFrameState *owner = NODE_HEADER(entity)->sprite;
        s32 masked_status = owner->clut & 0xFFC0;

        owner->clut = masked_status + (get_entity_class(entity) << 2);
    }
}
