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
#include "m2c_compat.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/effect.h"



u8 * append_item_reveal_text(s32, u8 *); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "dungeon/data.h"

   /* call_arg in update_player_eating_action */


/* Turn the actor, spawn the action object and message, and handle completion. */
void update_player_eating_action(ActorRecord *controller, ObjectPosition *target_position, SpriteFrameState *actor, ActorRecord *transform) {
    void *text_start;
    void *text_cursor;
    s32 state;
    HeldItemAttachmentNode *spawned;
    ObjectPosition *position;
    HeldItemAttachment *spawned_state;
    SpriteFrameState *animation_actor;
    u8 *animation_entry;
    u8 *animation_table;
    PlayerRecord *player = (PlayerRecord *)controller;
    Rec_func_8008ACDC_arg0 *controller_view = (Rec_func_8008ACDC_arg0 *)controller;

    state = controller->action_phase;
    switch (state) {
    case 0:
        if ((((g_game_work.view.camera_rotation.parts.viewAngle +
               transform->facing + 0x100) >> 9) & 7) == 2) {
            animation_actor = actor;
            animation_table = player_eating_direction_frames;
            animation_actor->frameTable = animation_table;
            animation_entry = (((g_game_work.view.camera_rotation.parts.viewAngle +
                                 transform->facing + 0x100) >> 9) & 7) + animation_table;
            set_sprite_animation_frame(
                animation_actor,
                *animation_entry,
                0,
                1);
            controller->action_phase++;
            break;
        }
        transform->facing =
            transform->facing + 0x200;
        break;
    case 1:
        if (find_flagged_record_by_id(actor->source, 0) == 0) {
            return;
        }
        if (player->pending_item_action == &held_item_record) {
            controller_view->unk_124 = 0;
            controller->flags1C &= 0xFFEFFFFF;
        }
        spawned = create_item_render_object(
            NODE_HEADER(controller), controller_view->unk_110, 0, 0, 0);
        if (spawned != NULL) {
            spawned->header.update_callback = update_held_item_attachment;
            position = spawned->header.position;
            position->x.w.i =
                (actor->tile_x << 6) + 0x20;
            position->y.w.i =
                (actor->tile_y << 6) + 0x20;
            position->z.w.i =
                transform->ground_height - 0x30;
            spawned_state = &spawned->attachment;
            spawned_state->lifetime = 0x1E;
            spawned_state->visibility = 2;
            spawned_state->source_sprite = (struct TileObject *)actor;
            spawned_state->target_position = target_position;
            spawned_state->item = (DungeonItemEntry *)(((void *)controller) + 0x108);
            text_cursor = get_unused_text_buffer();
            text_start = text_cursor;
            text_cursor = write_text_byte_and_advance(8, text_cursor);
            text_cursor = append_entity_display_text(transform, text_cursor);
            text_cursor = expand_text_control_codes(dungeon_player_eating_ate_infix_message, text_cursor);
            text_cursor = append_item_name_with_value(
                player->pending_item_action, text_cursor);
            text_cursor = expand_text_control_codes(dungeon_player_eating_period_message, text_cursor);
            text_cursor = append_item_reveal_text(
                controller_view->unk_110, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(text_start);
            play_sound_if_enabled(0x509);
        }

        controller->action_phase++;
        break;
    case 2:
        if ((actor->flags & 0xE000) == 0) {
            return;
        }
        if (controller_view->unk_110 != 0) {
            begin_deferred_player_item_effect(controller, target_position, actor, transform);
            return;
        }
        controller->unk_8C.address = handle_player_input;
        break;
    }
}
