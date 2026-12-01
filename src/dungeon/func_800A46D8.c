#include "dungeon.h"
#include "shared/object_node.h"

/* An actor with no current sprite frame uses the direct frame table. */
s32 has_direct_actor_sprite_frames(ActorRecord *record) {
    if (NODE_HEADER(record)->sprite->frame_entry == 0) {
        return 1;
    }

    {
        s32 value_offset = record->species - 46;

        return (u32)value_offset < 2;
    }
}
