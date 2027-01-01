#include "dungeon/player.h"
#include "dungeon/player/held_item_kind_data.h"
#include "dungeon/system.h"
#include "dungeon/item/message/text.h"
#include "dungeon/item/message.h"
#include "engine/graphics.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/player/item.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/actor/effect.h"
#include "dungeon/item.h"
#include "dungeon/data.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/audio_commands.h"

/* Face the camera, show the food and eating message, then start any pending item effect or restore input. */
void update_player_eating_action(PlayerRecord *player, ObjectPosition *target_position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    void *text_start;
    u8 *text_cursor;
    ObjectNodeHeader *spawned;
    ObjectPosition *position;
    HeldItemAttachment *spawned_state;
    u8 *animation_entry;
    u8 *animation_table;

    switch (player->actor.action_phase) {
    case PLAYER_EAT_BEGIN:
        if (VIEW_DIRECTION(actor->creature.facing) == VIEW_DIRECTION_FRONT) {
            animation_table = player_eating_direction_frames;
            sprite->frameTable = animation_table;
            animation_entry = VIEW_DIRECTION(actor->creature.facing) + animation_table;
            set_sprite_animation_frame(
                sprite,
                *animation_entry,
                0,
                PLAYER_SPRITE_SLOT);
            player->actor.action_phase++;
            break;
        }
        actor->creature.facing += ANGLE_STEP;
        break;
    case PLAYER_EAT_MESSAGE:
        if (find_first_sprite_attachment_by_id(sprite->source, 0) == NULL) {
            return;
        }
        if (player->pending_item_action == &held_item_record) {
            player->carried_or_pushed_object = NULL;
            player->actor.creature.state_flags &= ~ACTOR_CARRYING;
        }
        spawned = create_item_render_object(
            &NODE_HEADER(player)->next, player->pending_item_action, 0, 0, 0);
        if (spawned != NULL) {
            spawned->update_callback = update_held_item_attachment;
            position = spawned->position;
            position->x.w.i =
                tile_center(sprite->tile_x);
            position->y.w.i =
                tile_center(sprite->tile_y);
            position->z.w.i =
                actor->creature.ground_height - 48;
            spawned_state = NODE_BODY(spawned);
            spawned_state->lifetime = 30;
            spawned_state->attachment_mode = HELD_IGNORE_MISSING_ATTACHMENT;
            spawned_state->source_sprite = sprite;
            spawned_state->target_position = target_position;
            spawned_state->item = &player->shown_item;
            text_cursor = get_unused_text_buffer();
            text_start = text_cursor;
            text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, text_cursor);
            text_cursor = append_entity_display_text(actor, text_cursor);
            text_cursor = expand_text_control_codes(dungeon_player_eating_ate_infix_message, text_cursor);
            text_cursor = append_item_name_with_value(
                player->pending_item_action, text_cursor);
            text_cursor = expand_text_control_codes(dungeon_player_eating_period_message, text_cursor);
            text_cursor = identify_item_and_append_reveal_text(
                player->pending_item_action, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(text_start);
            play_sound_if_enabled(AUDIO_EAT);
        }

        player->actor.action_phase++;
        break;
    case PLAYER_EAT_FINISH:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        if (player->pending_item_action != NULL) {
            begin_deferred_player_item_effect(&player->actor, target_position, sprite, actor);
            return;
        }
        player->actor.action_callback.player_handler = handle_player_input;
        break;
    }
}
