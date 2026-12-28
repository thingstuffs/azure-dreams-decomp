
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
    ActorRecord *active_object = primary_actor_record;
    SpriteFrameState *state_data = &reference_tile_object;


    if (state_data->frame_index == 2) {
        u8 *facing_frames = state_data->frameTable;
        u8 direction_entry = facing_frames[
                 VIEW_DIRECTION(active_object->creature.facing)];
        texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(state_data, direction_entry,
            4, 1);
        NODE_MARK_REMOVE(body);
    }
}
