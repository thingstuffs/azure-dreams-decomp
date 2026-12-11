#include "common.h"
#include "engine/entity.h"
#include "shared/entity.h"

#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

extern s32 get_entity_class(ActorRecord *actor);

/* Update the owner's status word for entities with type IDs from 3 through 45. */
void update_owner_class_bits(void *entity)
{
    u8 type_id = ((u8 *)entity)[0x13];

    if ((u32)(type_id - 3) < 0x2B) {
        SpriteFrameState *owner = NODE_HEADER(entity)->sprite;
        s32 masked_status = owner->clut & 0xFFC0;

        owner->clut = masked_status + (get_entity_class((ActorRecord *)entity) << 2);
    }
}
