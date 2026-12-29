#include "engine/scene.h"
#include "dungeon/item/message.h"
#include "shared/item_ids.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/player/item.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player.h"
#include "dungeon/system.h"

#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"




enum PlayerItemUsePhase {
    PLAYER_ITEM_ALIGN = 0,
    PLAYER_ITEM_DISPLAY = 1,
    PLAYER_ITEM_COMPLETE = 2,
};

/* Advances a directional animation, spawns its effect and message, and handles completion. */
void animate_and_display_item_use(PlayerRecord *body, ObjectPosition *target_position, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR offset;
    ObjectNodeHeader *effect_obj;
    ObjectPosition *effect_position;
    HeldItemAttachment *effect;
    DungeonItemEntry *pending_item;
    void *text;
    void *text_root;
    u8 *text_cursor;
    s16 timer;
    s32 base_angle;
    s32 signed_angle;
    s32 angle;
    s32 item_z; /* The height of the item is computed in this local because the original does it so. */

    switch (body->actor.action_phase) {
    case PLAYER_ITEM_ALIGN:
        if (body->actor.action_id == PLAYER_STATE_USE_ITEM) {
            SpriteFrameState *anim_sprite = sprite;   /* This local is needed to match the original. */
            u8 *anim_table = player_carry_frames;

                           /* The locals here are needed to match the original. */
            anim_sprite->frameTable = anim_table;
            set_sprite_animation_frame(
                anim_sprite,
                anim_table[VIEW_DIRECTION(actor->creature.facing)],
                0,
                1);
            body->actor.action_phase++;
            return;
        }

                   /* The locals here are needed to match the original. */
        base_angle = g_game_work.view.camera_rotation.parts.viewAngle;
        signed_angle = actor->creature.facing;

                       /* angle holds facing read as a u16 to match the original. */
        angle = (u16)actor->creature.facing;
        if (NEAREST_DIRECTION(base_angle + signed_angle) == VIEW_DIRECTION_FRONT) {
            u8 *anim_table;
            SpriteFrameState *anim_sprite = sprite;
            anim_table = player_carry_frames;   /* anim_table is a separate local to match the original. */

            anim_sprite->frameTable = anim_table;
            set_sprite_animation_frame(
                anim_sprite,
                anim_table[VIEW_DIRECTION(actor->creature.facing)],
                0,
                1);
            body->actor.action_phase++;
            return;
        }

        actor->creature.facing = angle + ANGLE_STEP;
        return;
    case PLAYER_ITEM_DISPLAY:
        if (get_sprite_attachment_offset(sprite->source, sprite, &offset, 0) == 0 &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }

        if (!(actor->creature.state_flags & ACTOR_CARRYING)) {
            effect_obj = create_item_render_object(
                &NODE_HEADER(body)->next, body->pending_item_action, 0, 0, 0);
            if (effect_obj != 0) {

                effect_obj->update_callback = update_held_item_attachment;
                effect_position = effect_obj->position;
                effect_position->x.w.i = tile_center(sprite->tile_x);
                effect_position->y.w.i = tile_center(sprite->tile_y);

                effect = NODE_BODY(effect_obj);
                if (sprite->flags & SPRITE_OFFSCREEN) {
                    effect_position->z.w.i = actor->creature.ground_height - 0x50;
                } else {
                    effect_position->x.w.i += offset.vx;
                    effect_position->y.w.i += offset.vy;
                    item_z = (u16)offset.vz;
                    item_z += (u16)actor->creature.ground_height;
                    effect_position->z.w.i = item_z;
                }
                effect->lifetime = 0x1E;
                effect->attachment_mode = 2;
                effect->source_sprite = sprite;
                effect->target_position = target_position;
                effect->item = &body->shown_item;

                pending_item = body->pending_item_action;
                if (pending_item != 0 && pending_item->kind == ITEM_KIND_BALL &&
                    pending_item->amount != 0) {
                    effect->pulse = 1;
                    effect->lifetime = 0x3C;
                }
            }

            text_root = get_unused_text_buffer();
            text_cursor = append_entity_display_text(actor, write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, text_root));
            text_cursor = expand_text_control_codes(dungeon_map_item_used_infix_message, text_cursor);
            text_cursor = append_item_name_with_value(body->pending_item_action, text_cursor);
            text = expand_text_control_codes(dungeon_map_item_used_period_message, text_cursor);
            pending_item = body->pending_item_action;
            if (pending_item->kind != ITEM_KIND_BALL) {
                text = identify_item_and_append_reveal_text(pending_item, text);
            }
            clear_byte_and_advance(text);
            display_text_with_fullwidth_adjustment(text_root);
        }

        body->actor.action_timer = 0x1E;
        body->actor.action_phase++;
        return;
    case PLAYER_ITEM_COMPLETE:
        if ((sprite->flags & SPRITE_OFFSCREEN) ||
            (timer = body->actor.action_timer - 1,
             body->actor.action_timer = timer,
             timer <= 0)) {
            if (body->pending_item_action != 0) {
                begin_deferred_player_item_effect(body, target_position, sprite, actor);
                return;
            }
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
                           /* Written this way to match the original; the simpler form does not. */
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            body->actor.action_callback.player_handler = handle_player_input;
        }
        return;
    }
}
