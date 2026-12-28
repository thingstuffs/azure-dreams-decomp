#include "dungeon/effect/motion.h"
#include "shared/audio_commands.h"
#include "shared/sound_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/actor.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "engine/graphics.h"
#include "dungeon/item/message.h"
#include "dungeon/item/state.h"
#include "dungeon/actor/state.h"
#include "slus.h"
#include "dungeon/system.h"

#include "dungeon/data.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/object.h"
#include "engine/scene.h"
#include "dungeon/item.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/disc_layout.h"


/* ActorRecord.action_phase of PLAYER_STATE_FUSE_FAMILIARS. */
enum PlayerFusionPhase {
    PLAYER_FUSION_BEGIN = 0, /* make the sound track ready; without two familiars go to FINISH */
    PLAYER_FUSION_TURN = 1, /* turn to the camera */
    PLAYER_FUSION_DROP_STAND_IN = 2, /* let a stand-in body fade out */
    PLAYER_FUSION_HOLD_FAMILIARS = 3, /* wait for other actions, then stop both familiars */
    PLAYER_FUSION_GATHER = 4, /* darken the view and bring both to the sides of the player in 32 ticks */
    PLAYER_FUSION_PLAYER_EFFECTS = 5, /* wait 16 ticks, then create the effects at the player */
    PLAYER_FUSION_FAMILIAR_EFFECTS = 6, /* wait 32 ticks, then create the effects at both familiars */
    PLAYER_FUSION_SHOW_PAIR = 7, /* draw both inside the ellipse for 60 ticks */
    PLAYER_FUSION_CHOOSE_RESULT = 8, /* eight ticks later look up the result; without one go to PAUSE */
    PLAYER_FUSION_MERGE = 9, /* darken both for 38 ticks, then make one of them */
    PLAYER_FUSION_PAUSE = 10, /* wait 64 ticks, without a result 32 */
    PLAYER_FUSION_SEND_BACK = 11, /* brighten the view and send the familiars back in 32 ticks */
    PLAYER_FUSION_END_POSE = 12, /* set the last frames */
    PLAYER_FUSION_FINISH = 13, /* wait for the end of the frames, then end the turn */
};

/* Runs the player's fusion: gathers both familiars, merges them into one and empties the other slot, or says they
 * cannot fuse. */
void update_player_familiar_fusion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    void *message_id;
    GameWork *scene = &g_game_work;
    u32 result_flags;
    u8 brightness;
    GameWork *restore_scene;
    s16 *row_x;

    switch (body->action_phase) {
        union ViewTint *tint;
        ActorRecord *familiar;
        SpriteFrameState *child_sprite;
        void *message_text;
        s32 object_index_m;
        ObjectPosition *child_position;
        s32 table_index_m;
    case PLAYER_FUSION_BEGIN:
        if (body->tail.player.familiars[0] == 0 || body->tail.player.familiars[1] == 0) {
            body->action_phase = PLAYER_FUSION_FINISH;
            return;
        }
        sound_set_cd_cue_parameters(0, cd_cue_base, TOWER_SOUND_FUSION_FROM, TOWER_SOUND_FUSION_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), 0);
        body->action_phase++;
        return;

    case PLAYER_FUSION_TURN:
    {
        if (VIEW_DIRECTION(actor->creature.facing) == VIEW_DIRECTION_FRONT) {
            sprite->frameTable = player_facing_camera_direction_frames;
            set_sprite_animation_frame(sprite, player_facing_camera_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
            body->action_phase++;
            return;
        }
        actor->creature.facing += ANGLE_STEP;
        return;
    }

    case PLAYER_FUSION_DROP_STAND_IN:
        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            familiar = body->tail.player.familiars[object_index_m];
            if (familiar->creature.property_flags & ACTOR_STAND_IN) {
                begin_actor_fade_out(familiar, NODE_HEADER(familiar)->position, NODE_HEADER(familiar)->sprite,
                    familiar);
            }
        }
        body->action_phase++;
        return;

    case PLAYER_FUSION_HOLD_FAMILIARS:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }

        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            familiar = body->tail.player.familiars[object_index_m];
            familiar->creature.property_flags |= ACTOR_MOTION_HELD;
            familiar->creature.action_param = familiar->creature.facing;
        }

        body->action_phase++;
        body->action_timer = 32;
        /* fallthrough */
    case PLAYER_FUSION_GATHER:
        brightness = scene->view.tint.parts.r + (32 - scene->view.tint.parts.r) / body->action_timer;
        tint = &scene->view.tint;
        scene->view.tint.parts.r = brightness;
        tint->parts.g = brightness;
        tint->parts.b = brightness;
        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            table_index_m = (((object_index_m << 11) - g_game_work.view.camera_rotation.parts.viewAngle + 0x100) >> 9) & 7;
            familiar = body->tail.player.familiars[object_index_m];
            child_position = NODE_HEADER(familiar)->position;
            child_position->x.w.i += (((sprite->tile_x + dir_step_x[table_index_m]) << TILE_SHIFT) + TILE_SIZE / 2 - child_position->x.w.i) / body->action_timer;
            child_position->y.w.i += (((sprite->tile_y + dir_step_y[table_index_m]) << TILE_SHIFT) + TILE_SIZE / 2 - child_position->y.w.i) / body->action_timer;
            child_position->z.w.i += (position->z.w.i - child_position->z.w.i) / body->action_timer;

            if (VIEW_DIRECTION(familiar->creature.facing) != VIEW_DIRECTION_FRONT) {
                familiar->creature.facing += ANGLE_STEP;
            }
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        tint->word = GPU_COLOR_WORD(GPU_POLY_FT4, 0x202020);
        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            s32 table_index;
            s32 x;
            s32 y;
            familiar = body->tail.player.familiars[object_index_m];
            table_index = (((object_index_m << 11) - g_game_work.view.camera_rotation.parts.viewAngle + 0x100) >> 9) & 7;
            x = sprite->tile_x + dir_step_x[table_index];
            child_position = NODE_HEADER(familiar)->position;
            child_position->x.w.i = (x << TILE_SHIFT) + TILE_SIZE / 2;
            y = sprite->tile_y + dir_step_y[table_index];
            child_position->y.w.i = (y << TILE_SHIFT) + TILE_SIZE / 2;
            child_position->z.w.i = position->z.w.i;
        }
        body->action_timer = 16;
        body->action_phase++;
        return;

    case PLAYER_FUSION_PLAYER_EFFECTS:
    {
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        create_six_trailing_effects(position->x.w.i, position->y.w.i,
            position->z.w.i, sprite);
        body->action_timer = 32;
        body->action_phase++;
        return;
    }

    case PLAYER_FUSION_FAMILIAR_EFFECTS:
    {
        GpuRectBuffer texture_rect;
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            familiar = body->tail.player.familiars[object_index_m];
            create_six_trailing_effects_for_target(position, NODE_HEADER(familiar)->position, familiar, sprite);
        }
        body->action_phase++;
        body->action_timer = 60;
        texture_rect.rect.x = 0x340;
        texture_rect.rect.y = 0x180;
        texture_rect.rect.w = texture_rect.rect.h = 0x40;
        draw_textured_ellipse(paired_sequence_ellipse_parameters, &texture_rect, 1, 0);
        return;
    }

    case PLAYER_FUSION_SHOW_PAIR:
        draw_paired_clipped_sprites(body->tail.player.familiars[0], body->tail.player.familiars[1]);
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case PLAYER_FUSION_CHOOSE_RESULT:
        draw_paired_clipped_sprites(body->tail.player.familiars[0], body->tail.player.familiars[1]);
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        if (has_enough_available_nodes(13) == 0) {
            return;
        }
        message_id = get_unused_text_buffer();
        message_text = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_id);
        message_text = append_entity_display_text(body->tail.player.familiars[0], message_text);
        message_text = expand_text_control_codes(paired_sequence_link_text, message_text);
        message_text = append_entity_display_text(body->tail.player.familiars[1], message_text);
        message_text = expand_text_control_codes(fusion_period, message_text);
        familiar =
            choose_fusion_form_and_element(body->tail.player.familiars[0],
            body->tail.player.familiars[1],
            &result_flags);
        actor->creature.target = familiar;
        if (familiar != 0) {
            ActorRecord *other;
            for (object_index_m = 0; object_index_m < 2; object_index_m++) {
                s16 slot_index = object_index_m;

                other = body->tail.player.familiars[object_index_m];
                create_linked_graphic_chain(NODE_HEADER(other)->position, other,
                    slot_index, familiar == other);
                if (familiar == body->tail.player.familiars[object_index_m]) {
                    s32 index;
                    s32 x;
                    s32 y;
                    index = ((-g_game_work.view.camera_rotation.parts.viewAngle + 0x500) >> DIRECTION_SHIFT) & DIRECTION_MASK;
                    x = sprite->tile_x + dir_step_x[index];
                    y = sprite->tile_y + dir_step_y[index];
                    create_positioned_graphic_object(tile_center(x),
                        tile_center(y),
                        actor->creature.ground_height, slot_index, familiar);
                }
            }
            for (object_index_m = 0; object_index_m < 2; object_index_m++) {
                familiar = body->tail.player.familiars[object_index_m];
                child_sprite = NODE_HEADER(familiar)->sprite;
                child_sprite->tpage_abr = BLEND_ADD;
                child_sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                child_sprite->clut -= CLUT_ROWS(2);
            }
            body->action_timer = 38;
            body->action_phase++;
        } else {
            message_text = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, message_text);
            message_text = expand_text_control_codes(paired_sequence_second_line_text, message_text);
            body->action_timer = 32;
            body->action_phase += PLAYER_FUSION_PAUSE - PLAYER_FUSION_CHOOSE_RESULT;
        }
        clear_byte_and_advance(message_text);
        display_text_with_fullwidth_adjustment(message_id);
        return;

    case PLAYER_FUSION_MERGE:
        draw_paired_clipped_sprites(body->tail.player.familiars[0], body->tail.player.familiars[1]);
        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            familiar = body->tail.player.familiars[object_index_m];
            child_sprite = NODE_HEADER(familiar)->sprite;
            child_sprite->color.c.r -= child_sprite->color.c.r >> 1;
            child_sprite->color.c.g -= child_sprite->color.c.g >> 1;
            child_sprite->color.c.b -= child_sprite->color.c.b >> 1;
            if (child_sprite->color.c.r < 5) {
                child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = 0;
            }
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        familiar = actor->creature.target;
        if (familiar != 0) {
            ActorRecord **first_slot;
            ActorRecord **text_slot;
            ActorRecord **removed_slot;

            message_id = get_unused_text_buffer();
            first_slot = &body->tail.player.familiars[0];
            text_slot = first_slot;
            if (*first_slot != familiar) {
                text_slot = &body->tail.player.familiars[1];
            }
            message_text = append_entity_display_text(*text_slot, message_id);
            message_text = expand_text_control_codes(paired_sequence_target_suffix_text, message_text);
            text_slot = first_slot;
            if (*first_slot == familiar) {
                text_slot = &body->tail.player.familiars[1];
            }
            message_text = append_entity_display_text(*text_slot, message_text);
            message_text = expand_text_control_codes(fusion_period, message_text);
            message_text = append_sixteen_frame_wait(message_text);
            message_text = clear_byte_and_advance(message_text);
            message_text = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, message_text);
            display_text_with_fullwidth_adjustment(message_id);
            familiar = merge_creature_abilities_and_state(body->tail.player.familiars[0],
                body->tail.player.familiars[1], 0);
            removed_slot = first_slot;
            if (*first_slot == familiar) {
                removed_slot = &body->tail.player.familiars[1];
            }
            *removed_slot = 0;
            message_id = get_unused_text_buffer();
            message_text = build_actor_talent_name_list(familiar, message_id);
            clear_byte_and_advance(message_text);
            display_text_with_fullwidth_adjustment(message_id);
        }
        object_index_m = 0;
        restore_scene = &g_game_work;
        row_x = dir_step_x;
update_familiar_slot:
        familiar = body->tail.player.familiars[object_index_m];
        if (familiar != 0) {
            s32 index;
            s32 x;
            s32 y;
            child_position = NODE_HEADER(familiar)->position;
            child_sprite = NODE_HEADER(familiar)->sprite;
            child_sprite->color.word = COLOR_NEUTRAL;
            child_sprite->tpage_abr = 0;
            child_sprite->clut &= 0x3F;
            child_sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            index = ((-restore_scene->view.camera_rotation.parts.viewAngle + 0x500) >> DIRECTION_SHIFT) & DIRECTION_MASK;
            x = sprite->tile_x + row_x[index];
            child_position->x.w.i = (x << TILE_SHIFT) + TILE_SIZE / 2;
            y = sprite->tile_y + dir_step_y[index];
            child_position->y.w.i = (y << TILE_SHIFT) + TILE_SIZE / 2;
            child_position->z.w.i = position->z.w.i;
            create_four_groups_of_angular_effects(child_position->x.w.i, child_position->y.w.i,
                child_position->z.w.i - 0x20, 16);
        }
        object_index_m++;
        if (object_index_m < 2)
            goto update_familiar_slot;
        body->action_timer = 64;
        body->action_phase++;
        return;

    case PLAYER_FUSION_PAUSE:
    {
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 32;
        body->action_phase++;
        return;
    }

    case PLAYER_FUSION_SEND_BACK:
    {
        s32 shade;

        tint = &scene->view.tint;
        shade = scene->view.tint.parts.r + (COLOR_NEUTRAL_LEVEL - scene->view.tint.parts.r) / body->action_timer;
        scene->view.tint.parts.r = shade;
        tint->parts.b = shade;
        tint->parts.g = shade;
        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            familiar = body->tail.player.familiars[object_index_m];
            if (familiar != 0) {

                child_sprite = NODE_HEADER(familiar)->sprite;
                child_position = NODE_HEADER(familiar)->position;
                child_position->x.w.i += ((child_sprite->tile_x << TILE_SHIFT) + TILE_SIZE / 2 - child_position->x.w.i) / body->action_timer;
                child_position->y.w.i += ((child_sprite->tile_y << TILE_SHIFT) + TILE_SIZE / 2 - child_position->y.w.i) / body->action_timer;
                child_position->z.w.i += (familiar->creature.ground_height - child_position->z.w.i) / body->action_timer;
                familiar->creature.facing &= ANGLE_MASK;
                familiar->creature.action_param &= 0xFFF;
                if (familiar->creature.facing != familiar->creature.action_param) {
                    familiar->creature.facing += ANGLE_STEP;
                }
            }
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        tint->word = GPU_COLOR_WORD(GPU_POLY_FT4, 0x808080);
        for (object_index_m = 0; object_index_m < 2; object_index_m++) {
            familiar = body->tail.player.familiars[object_index_m];
            if (familiar != 0) {
                child_sprite = NODE_HEADER(familiar)->sprite;
                child_position = NODE_HEADER(familiar)->position;
                child_position->x.w.i = tile_center(child_sprite->tile_x);
                child_position->y.w.i = tile_center(child_sprite->tile_y);
                child_position->z.w.i = familiar->creature.ground_height;
                familiar->creature.property_flags &= ~ACTOR_MOTION_HELD;
            }
        }
        body->action_phase++;
        return;
    }

    case PLAYER_FUSION_END_POSE:
        sprite->frameTable = player_facing_camera_end_direction_frames;
        set_sprite_animation_frame(sprite, player_facing_camera_end_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        body->action_phase++;
        return;

    case PLAYER_FUSION_FINISH:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        body->action_callback.player_handler = handle_player_input;

    }
}
