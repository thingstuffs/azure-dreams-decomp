
#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"

#include "engine/texture.h"
#include "dungeon/monster/ghosh.h"

/* At frame 2 of the player's animation: selects the frames for the player's direction as seen by the camera and ends
 * this task. */
void select_player_frame_for_facing(void *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    ActorRecord *primary_actor = primary_actor_record;
    SpriteFrameState *reference_sprite = &reference_tile_object;

    if (reference_sprite->frame_index == 2) {
        u8 *facing_frames = reference_sprite->frameTable;
        u8 direction_entry = facing_frames[VIEW_DIRECTION(primary_actor->creature.facing)];
        set_sprite_frame_and_request_upload(
            reference_sprite, direction_entry, 4, 1);
        NODE_MARK_REMOVE(body);
    }
}
