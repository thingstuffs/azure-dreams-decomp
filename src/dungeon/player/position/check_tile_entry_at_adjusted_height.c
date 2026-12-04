#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/level.h"
#include "dungeon/player/position.h"

/* Sample the tile and use its height for the entry lookup before restoring the actor height. */
s16 check_tile_entry_at_adjusted_height(void *context, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *state_data) {
    ActorRecord *state = state_data;
    s16 result;
    u16 saved_value;

    saved_value = ((u16)state->ground_height);
    state->ground_height = sample_terrain_surface_height((tile->tile_x << 6) | 0x20, (tile->tile_y << 6) | 0x20, saved_value - 0x20);
    result = find_flagged_tile_entry((ActorRecord *)context, motion, tile, state);
    state->ground_height = saved_value;
    return result;
}
