#include "dungeon.h"
#include "shared/object_node.h"

/* An actor with no current sprite frame uses the direct frame table. */
s32 has_direct_actor_sprite_frames(ActorRecord *actor) {
    if (NODE_HEADER(actor)->sprite->frame_entry == 0) {
        return 1;
    }

    {
        s32 value_offset = actor->species - 46;

        return (u32)value_offset < 2;
    }
}
