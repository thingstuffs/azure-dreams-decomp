#include "common.h"
#include "shared/tile_object.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/player/pending_record_values_g00577.h"

/*
 * Part callback: stores the command in pending_record_value and returns the sprite-source offset minus 12 with its
 * sign bit cleared.
 */
void *store_pending_value_and_get_source(void *unused_0, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, SpritePartCommand *part,
                                         void *unused_4) {
    pending_record_value[0] = part;
    return (void *)(((u32)reference_tile_object.source - sizeof(SpritePartCommand)) & 0x7FFFFFFF);
}
