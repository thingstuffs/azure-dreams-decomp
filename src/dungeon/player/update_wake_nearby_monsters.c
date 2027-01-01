#include "shared/actor_status_ids.h"
#include "shared/game_state.h"
#include "shared/actor_action.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "slus.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "shared/object_node.h"
#include "dungeon/item/message.h"

#include "shared/gpu_packets.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* ActorRecord.action_phase of the shout that wakes the monsters of the room. */
enum PlayerWakeMonstersPhase {
    PLAYER_WAKE_MONSTERS_WIND_UP = 0, /* wait for the end of the first frames */
    PLAYER_WAKE_MONSTERS_SHOUT = 1, /* wait for the end of the next ones, wake the monsters, give control back */
};

/* Run the player's shout: outside scripted scenes wake the sleepers in the player's room (in a corridor, those in all
 * corridors) and say whether anyone woke, then give back control. */
void update_wake_sleepers_by_room_index(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    s32 found_match;
    s16 match_result;
    s16 frames_left;
    s16 move_frames;
    u16 frame_count;
    DungeonGlobalStatus *count_state;
    ActorRecord *node;

    move_frames = g_dungeon_status.movement_frames_left;
    if (move_frames != 0) {
        position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / move_frames;
        position->velocity_y.v =
            (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / g_dungeon_status.movement_frames_left;
    } else {
        position->velocity_x.v = 0;
        position->velocity_y.v = 0;
    }
    count_state = &g_dungeon_status;
    frames_left = count_state->movement_frames_left;
    frame_count = count_state->movement_frames_left;
    if (frames_left != 0) {
        count_state->movement_frames_left = frame_count - 1;
    }

    switch (body->action_phase) {
    case PLAYER_WAKE_MONSTERS_WIND_UP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        start_camera_shake(16, 8);
        sprite->frameTable = player_wake_monsters_action_direction_frames;
        set_sprite_animation_frame(
            sprite,
            player_wake_monsters_action_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
            0,
            PLAYER_SPRITE_SLOT);
        body->action_phase++;
        return;

    case PLAYER_WAKE_MONSTERS_SHOUT:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        found_match = 0;
        if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
            void *message;

            node = NODE_BODY(actor->creature.next_actor_header);
            do {
                if ((reference_tile_object.room_index ==
                     (NODE_HEADER(node)->sprite->room_index)) &&
                    (get_entity_effect_value(&node->creature, STATUS_SLEEP) != 0)) {
                    end_actor_status_effects(node, STATUS_SLEEP);
                    found_match = 1;
                }
                node = NODE_BODY(node->creature.next_actor_header);
            } while (node != actor);

            match_result = found_match;
            if (match_result != 0) {
                message = &dungeon_wake_nearby_monsters_message;
            } else {
                message = &dungeon_wake_nearby_monsters_no_effect_message;
            }
            display_formatted_context_message(message);
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        body->action_callback.player_handler = handle_player_input;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    /* fallthrough */
    default:
        return;
    }
}
