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
#include "dungeon/player.h"

/* ActorRecord.action_phase of PLAYER_STATE_FUSE_FAMILIARS. */
enum PlayerFusionPhase {
    PLAYER_FUSION_BEGIN = 0, /* make the sound track ready; without two familiars go to FINISH */
    PLAYER_FUSION_TURN = 1, /* turn to the camera */
    PLAYER_FUSION_DROP_STAND_IN = 2, /* let a stand-in body fade out */
    PLAYER_FUSION_HOLD_FAMILIARS = 3, /* wait for other actions, then stop both familiars */
    PLAYER_FUSION_GATHER = 4, /* darken the view and bring both to the sides of the player in 32 ticks */
    /* Wait 16 ticks, then start trails 256 units above the player that converge on the player. */
    PLAYER_FUSION_PLAYER_EFFECTS = 5,
    /* Wait 32 ticks, then send trails from the player to each familiar and add sprites at both ends. */
    PLAYER_FUSION_FAMILIAR_EFFECTS = 6,
    PLAYER_FUSION_SHOW_PAIR = 7, /* draw both familiars for 60 ticks */
    /* Wait eight ticks and until 13 nodes are available, then choose the fusion result. Go to PAUSE if there is
     * none. */
    PLAYER_FUSION_CHOOSE_RESULT = 8,
    PLAYER_FUSION_MERGE = 9, /* darken both for 38 ticks, then make one of them */
    PLAYER_FUSION_PAUSE = 10, /* wait 64 ticks, without a result 32 */
    PLAYER_FUSION_SEND_BACK = 11, /* brighten the view and send the familiars back in 32 ticks */
    PLAYER_FUSION_END_POSE = 12, /* set the last frames */
    PLAYER_FUSION_FINISH = 13, /* wait for the end of the frames, then end the turn */
};

#define FUSION_TILE_CENTER(tile) (tile_origin(tile) + TILE_SIZE / 2)

/* Runs the player's fusion: gathers both familiars, merges them into one and empties the other slot, or says they
 * cannot fuse. */
void update_player_familiar_fusion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor) {
    void *message_start;
    GameWork *scene = &g_game_work;
    u32 fusion_element;
    u8 brightness;
    GameWork *camera_work;
    s16 *x_steps;

    switch (body->action_phase) {
        union ViewTint *tint;
        ActorRecord *familiar;
        SpriteFrameState *child_sprite;
        void *text_cursor;
        s32 familiar_index;
        ObjectPosition *child_position;
        s32 gather_dir;
    case PLAYER_FUSION_BEGIN:
        if (body->tail.player.familiars[COLLAR_SLOT_RED] == NULL ||
            body->tail.player.familiars[COLLAR_SLOT_BLUE] == NULL) {
            body->action_phase = PLAYER_FUSION_FINISH;
            return;
        }
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base, TOWER_SOUND_FUSION_FROM, TOWER_SOUND_FUSION_TO);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        body->action_phase++;
        return;

    case PLAYER_FUSION_TURN:
        if (VIEW_DIRECTION(actor->creature.facing) == VIEW_DIRECTION_FRONT) {
            sprite->frameTable = player_facing_camera_direction_frames;
            set_sprite_animation_frame(sprite,
                                       player_facing_camera_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            body->action_phase++;
            return;
        }
        actor->creature.facing += ANGLE_STEP;
        return;

    case PLAYER_FUSION_DROP_STAND_IN:
        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            familiar = body->tail.player.familiars[familiar_index];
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

        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            familiar = body->tail.player.familiars[familiar_index];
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
        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            gather_dir = NEAREST_DIRECTION(
                familiar_index * ANGLE_HALF_TURN - g_game_work.view.camera_rotation.parts.viewAngle);
            familiar = body->tail.player.familiars[familiar_index];
            child_position = NODE_HEADER(familiar)->position;
            child_position->x.w.i +=
                (FUSION_TILE_CENTER(sprite->tile_x + dir_step_x[gather_dir]) - child_position->x.w.i) /
                body->action_timer;
            child_position->y.w.i +=
                (FUSION_TILE_CENTER(sprite->tile_y + dir_step_y[gather_dir]) - child_position->y.w.i) /
                body->action_timer;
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
        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            s32 placement_dir;
            s32 x;
            s32 y;
            familiar = body->tail.player.familiars[familiar_index];
            placement_dir = NEAREST_DIRECTION(
                familiar_index * ANGLE_HALF_TURN - g_game_work.view.camera_rotation.parts.viewAngle);
            x = sprite->tile_x + dir_step_x[placement_dir];
            child_position = NODE_HEADER(familiar)->position;
            child_position->x.w.i = FUSION_TILE_CENTER(x);
            y = sprite->tile_y + dir_step_y[placement_dir];
            child_position->y.w.i = FUSION_TILE_CENTER(y);
            child_position->z.w.i = position->z.w.i;
        }
        body->action_timer = 16;
        body->action_phase++;
        return;

    case PLAYER_FUSION_PLAYER_EFFECTS:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        create_six_trailing_effects(position->x.w.i, position->y.w.i,
                                    position->z.w.i, sprite);
        body->action_timer = 32;
        body->action_phase++;
        return;

    case PLAYER_FUSION_FAMILIAR_EFFECTS: {
        GpuRectBuffer texture_rect;
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            familiar = body->tail.player.familiars[familiar_index];
            create_six_trailing_effects_for_target(position, NODE_HEADER(familiar)->position, familiar, sprite);
        }
        body->action_phase++;
        body->action_timer = 60;
        texture_rect.rect.x = 832;
        texture_rect.rect.y = 384;
        texture_rect.rect.w = texture_rect.rect.h = 64;
        draw_textured_ellipse(paired_sequence_ellipse_parameters, &texture_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        return;
    }

    case PLAYER_FUSION_SHOW_PAIR:
        draw_paired_clipped_sprites(body->tail.player.familiars[COLLAR_SLOT_RED],
                                    body->tail.player.familiars[COLLAR_SLOT_BLUE]);
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case PLAYER_FUSION_CHOOSE_RESULT:
        draw_paired_clipped_sprites(body->tail.player.familiars[COLLAR_SLOT_RED],
                                    body->tail.player.familiars[COLLAR_SLOT_BLUE]);
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        if (has_enough_available_nodes(13) == 0) {
            return;
        }
        message_start = get_unused_text_buffer();
        text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
        text_cursor = append_entity_display_text(body->tail.player.familiars[COLLAR_SLOT_RED], text_cursor);
        text_cursor = expand_text_control_codes(paired_sequence_link_text, text_cursor);
        text_cursor = append_entity_display_text(body->tail.player.familiars[COLLAR_SLOT_BLUE], text_cursor);
        text_cursor = expand_text_control_codes(fusion_period, text_cursor);
        familiar =
            choose_fusion_form_and_element(body->tail.player.familiars[COLLAR_SLOT_RED],
                                           body->tail.player.familiars[COLLAR_SLOT_BLUE],
                                           &fusion_element);
        actor->creature.target = familiar;
        if (familiar != NULL) {
            ActorRecord *slot_familiar;
            for (familiar_index = 0; familiar_index < 2; familiar_index++) {
                s16 slot_index = familiar_index;

                slot_familiar = body->tail.player.familiars[familiar_index];
                create_linked_graphic_chain(NODE_HEADER(slot_familiar)->position, slot_familiar,
                                            slot_index, familiar == slot_familiar);
                if (familiar == body->tail.player.familiars[familiar_index]) {
                    s32 index;
                    s32 x;
                    s32 y;
                    index = NEAREST_DIRECTION(-g_game_work.view.camera_rotation.parts.viewAngle + ANGLE_QUARTER_TURN);
                    x = sprite->tile_x + dir_step_x[index];
                    y = sprite->tile_y + dir_step_y[index];
                    create_positioned_graphic_object(tile_center(x),
                                                     tile_center(y),
                                                     actor->creature.ground_height, slot_index, familiar);
                }
            }
            for (familiar_index = 0; familiar_index < 2; familiar_index++) {
                familiar = body->tail.player.familiars[familiar_index];
                child_sprite = NODE_HEADER(familiar)->sprite;
                child_sprite->tpage_abr = BLEND_ADD;
                child_sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                child_sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            }
            body->action_timer = 38;
            body->action_phase++;
        } else {
            text_cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor);
            text_cursor = expand_text_control_codes(paired_sequence_second_line_text, text_cursor);
            body->action_timer = 32;
            body->action_phase += PLAYER_FUSION_PAUSE - PLAYER_FUSION_CHOOSE_RESULT;
        }
        clear_byte_and_advance(text_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        return;

    case PLAYER_FUSION_MERGE:
        draw_paired_clipped_sprites(body->tail.player.familiars[COLLAR_SLOT_RED],
                                    body->tail.player.familiars[COLLAR_SLOT_BLUE]);
        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            familiar = body->tail.player.familiars[familiar_index];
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
        if (familiar != NULL) {
            ActorRecord **first_slot;
            ActorRecord **text_slot;

            message_start = get_unused_text_buffer();
            first_slot = &body->tail.player.familiars[COLLAR_SLOT_RED];
            text_slot = first_slot;
            if (*first_slot != familiar) {
                text_slot = &body->tail.player.familiars[COLLAR_SLOT_BLUE];
            }
            text_cursor = append_entity_display_text(*text_slot, message_start);
            text_cursor = expand_text_control_codes(paired_sequence_target_suffix_text, text_cursor);
            text_slot = first_slot;
            if (*first_slot == familiar) {
                text_slot = &body->tail.player.familiars[COLLAR_SLOT_BLUE];
            }
            text_cursor = append_entity_display_text(*text_slot, text_cursor);
            text_cursor = expand_text_control_codes(fusion_period, text_cursor);
            text_cursor = append_sixteen_frame_wait(text_cursor);
            text_cursor = clear_byte_and_advance(text_cursor);
            text_cursor = write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
            familiar = merge_creature_abilities_and_state(body->tail.player.familiars[COLLAR_SLOT_RED],
                                                          body->tail.player.familiars[COLLAR_SLOT_BLUE], NULL);
            body->tail.player.familiars[*first_slot == familiar ? COLLAR_SLOT_BLUE : COLLAR_SLOT_RED] = NULL;
            message_start = get_unused_text_buffer();
            text_cursor = build_actor_talent_name_list(familiar, message_start);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
        }
        familiar_index = 0;
        camera_work = &g_game_work;
        x_steps = dir_step_x;
update_familiar_slot:
        familiar = body->tail.player.familiars[familiar_index];
        if (familiar != NULL) {
            s32 index;
            s32 x;
            s32 y;
            child_position = NODE_HEADER(familiar)->position;
            child_sprite = NODE_HEADER(familiar)->sprite;
            child_sprite->color.word = COLOR_NEUTRAL;
            child_sprite->tpage_abr = 0;
            child_sprite->clut &= CLUT_COLUMN_MASK;
            child_sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            index = NEAREST_DIRECTION(-camera_work->view.camera_rotation.parts.viewAngle + ANGLE_QUARTER_TURN);
            x = sprite->tile_x + x_steps[index];
            child_position->x.w.i = FUSION_TILE_CENTER(x);
            y = sprite->tile_y + dir_step_y[index];
            child_position->y.w.i = FUSION_TILE_CENTER(y);
            child_position->z.w.i = position->z.w.i;
            create_four_groups_of_angular_effects(child_position->x.w.i, child_position->y.w.i,
                                                  child_position->z.w.i - 32, 16);
        }
        familiar_index++;
        if (familiar_index < 2)
            goto update_familiar_slot;
        body->action_timer = 64;
        body->action_phase++;
        return;

    case PLAYER_FUSION_PAUSE:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        body->action_timer = 32;
        body->action_phase++;
        return;

    case PLAYER_FUSION_SEND_BACK: {
        s32 shade;

        tint = &scene->view.tint;
        shade = scene->view.tint.parts.r + (COLOR_NEUTRAL_LEVEL - scene->view.tint.parts.r) / body->action_timer;
        scene->view.tint.parts.r = shade;
        tint->parts.b = shade;
        tint->parts.g = shade;
        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            familiar = body->tail.player.familiars[familiar_index];
            if (familiar != NULL) {

                child_sprite = NODE_HEADER(familiar)->sprite;
                child_position = NODE_HEADER(familiar)->position;
                child_position->x.w.i +=
                    (FUSION_TILE_CENTER(child_sprite->tile_x) - child_position->x.w.i) / body->action_timer;
                child_position->y.w.i +=
                    (FUSION_TILE_CENTER(child_sprite->tile_y) - child_position->y.w.i) / body->action_timer;
                child_position->z.w.i +=
                    (familiar->creature.ground_height - child_position->z.w.i) / body->action_timer;
                familiar->creature.facing &= ANGLE_MASK;
                familiar->creature.action_param &= ANGLE_MASK;
                if (familiar->creature.facing != familiar->creature.action_param) {
                    familiar->creature.facing += ANGLE_STEP;
                }
            }
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        tint->word = GPU_COLOR_WORD(GPU_POLY_FT4, COLOR_NEUTRAL);
        for (familiar_index = 0; familiar_index < 2; familiar_index++) {
            familiar = body->tail.player.familiars[familiar_index];
            if (familiar != NULL) {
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
        set_sprite_animation_frame(sprite,
                                   player_facing_camera_end_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        body->action_phase++;
        return;

    case PLAYER_FUSION_FINISH:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        body->action_callback.player_handler = handle_player_input;
    }
}
