#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/player/position.h"
#include "dungeon/level/movement_limits.h"

/* Sample the tile and use its height for the entry lookup before restoring the actor height. */
s16 check_tile_entry_at_adjusted_height(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    s16 result;
    u16 saved_ground_height;

    saved_ground_height = actor->creature.ground_height;
    actor->creature.ground_height = sample_terrain_surface_height(
        tile_center(sprite->tile_x), tile_center(sprite->tile_y), saved_ground_height - HEIGHT_STEP);
    result = find_flagged_tile_entry(player, motion, sprite, actor);
    actor->creature.ground_height = saved_ground_height;
    return result;
}
