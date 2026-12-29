#include "script_symbols.h"
#include "common.h"
#include "engine/graphics.h"
#include "town/player/record.h"
#include "shared/game_state.h"
#include "town/minigame.h"
#include "engine/menu.h"
#include "town/minigame/gym.h"
#include "shared/sprite_frame_state.h"
#include "shared/town_handler_entries.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "engine/node.h"
#include "engine/runtime.h"
#include "engine/script.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/player.h"
#include "town/minigame/position.h"
#include "town/minigame/object.h"
#include "town/data.h"
#include "main/data.h"
#include "shared/direction.h"
#include "script_symbols.h"
#include "engine/text.h"

#define INIT_GYM_SCORE(node, body, image) { \
    (body) = NODE_BODY(node); \
    (node)->update_callback = update_gym_score_object; \
    register_node((node), project_sprite_chain); \
    (image) = (node)->sprite; \
    (image)->scale_x = (image)->scale_y = ONE; \
    (image)->source = &gym_sprite_source; \
    (image)->frame_index = 0; \
    (image)->frame_ticks = 0; \
    (image)->color.word = COLOR_NEUTRAL; \
}

/* Update the gym targets, score displays and finish sequence. */
void update_gym_minigame(GymState *state_obj) {
    MenuLineBody *tile = NULL;
    s32 row_or_interval;
    TownPlayerRecord *player = &town_player_record;
    s32 state;
    s16 timer;
    ObjectNodeHeader *obj;
    TextGlyphBody *text_body;
    GymScoreObject *thrown_object;
    ObjectPosition *position;
    SpriteFrameState *object_sprite;

    state = state_obj->state;
    timer = state_obj->timer - 1;
    state_obj->timer = timer;
    switch (state) {
    case GYM_BEGIN:
        if (test_resident_bit(F_sbs08_pad02) != 0) {
            ObjectPosition *motion;
            s32 angle;

            angle = player->facing;
            angle = (angle + ANGLE_FULL_TURN) & FACING_STEP_MASK;
            player->facing = angle;
            SD_Call(AUDIO_FADE_SEQUENCE_FAST);
            clear_resident_bit(F_sbs08_pad02);
            state_obj->timer = 4;
            state_obj->flags = 0;
            state_obj->state++;
            motion = &view_reference_entity;
            motion->velocity_x.v = motion->velocity_y.v = 0;
            motion->velocity_z.v = WORLD_UNITS(-32);
            player->action_callback = invoke_object_state_callback;
            player->sub_callback = apply_gravity_and_clamp_to_surface;
            state_obj->score = 0;
        }
        break;

    case GYM_TURN:
        player->facing =
            (player->facing + ANGLE_STEP) & ANGLE_MASK;
        if (state_obj->timer <= 0) {
            ObjectPosition *motion = &view_reference_entity;
            s32 y_speed;

            state_obj->timer = 8;
            motion->velocity_x.v =
                (WORLD_UNITS(0x380) - motion->x.v) / state_obj->timer;
            y_speed = (WORLD_UNITS(0x380) - motion->y.v) /
                state_obj->timer;
            motion->velocity_z.v = WORLD_UNITS(-12);
            motion->velocity_y.v = y_speed;
            state_obj->state++;
        }
        break;

    case GYM_GO_TO_PLACE:
    {
        s32 masked_angle;

        masked_angle = ((u16)player->facing + ANGLE_STEP) & ANGLE_MASK;
        player->facing = masked_angle;
        if (state_obj->timer <= 0) {
            ObjectPosition *motion = &view_reference_entity;

            motion->velocity_x.v = motion->velocity_y.v = 0;
            if (masked_angle == 0) {
                state_obj->state++;
            }
        }
    }
        break;

    case GYM_LAND:
    {
        ObjectPosition *motion = &view_reference_entity;
        s8 node_flags;
        ObjectNodeHeader **list_head;

        player->facing =
            (player->facing + ANGLE_STEP) & ANGLE_MASK;
        if (motion->z.w.i >= query_ground_height(motion)) {
            s32 cur_angle = player->facing;

            motion->velocity_x.v = motion->velocity_y.v = 0;
            if ((cur_angle == 0) && (is_runtime_script_or_map_change_pending() == 0)) {
                SD_Call(AUDIO_PLAY_SEQUENCE);
                node_flags = NODE_PLAIN_SPRITE;
                list_head = &NODE_HEADER(player)->next;
                player->sub_callback = apply_gravity_and_clamp_to_surface;
                gym_lane = GYM_LANE_CENTER;
                motion->y.v = WORLD_UNITS(0x380);
                {
                    s32 *velocity_y = &motion->velocity_y.v;

                    *velocity_y = 0;
                }
                gym_lane_delay = 0;
                view_reference_entity.x.v = gym_view_reference_x << 16;

                obj = allocate_list_node(node_flags, list_head);
                if (obj != NULL) {
                    obj->update_callback = gym_object_callback;
                    register_node(obj, build_menu_line_tile_packets);
                    tile = NODE_BODY(obj);
                    tile->panel.x = 0xC8;
                    tile->panel.y = 0xA0;
                    tile->panel.width = 0x60;
                    tile->panel.height = 0x1C;
                    tile->panel.blend_mode = BLEND_RATE_SUBTRACT;
                    tile->panel.flags = MENU_LINE_SEMI_TRANS;
                    tile->panel.color = MINIGAME_PANEL_GRAY;
                    tile->owner = state_obj;
                }

                for (row_or_interval = 1; row_or_interval >= 0; row_or_interval--) {
                    obj = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
                    if (obj != NULL) {
                        text_body = NODE_BODY(obj);

                        obj->update_callback = update_linked_four_column_number;
                        register_node(obj, build_text_glyph_sprites);
                        text_body->x = 0xCC;
                        text_body->blend_mode = BLEND_RATE_ADD_QUARTER;
                        text_body->y = 0xA4 + row_or_interval * 0xC;
                        text_body->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
                        text_body->color = COLOR_NEUTRAL;
                        text_body->owner = state_obj;
                        text_body->number = row_or_interval ? &state_obj->score : &GAME_STATE->gym_high_score;
                        text_body->text = gym_score_text_buffer_pointers[row_or_interval];
                    }
                }

                obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
                if (obj != NULL) {

                    INIT_GYM_SCORE(obj, thrown_object, object_sprite);
                    position = obj->position;
                    position->x.v = WORLD_UNITS(0x380);
                    position->y.v = WORLD_UNITS(0x3C0);
                    position->z.v = 0;
                    thrown_object->controller = state_obj;
                    thrown_object->state = GYM_OBJECT_FIRST;
                    thrown_object->timer = 4;
                }
                set_player_direction_frames(pick_up_direction_frames);
                state_obj->state++;
            }
        }
    }
        break;

    case GYM_PICK_UP:
        if (reference_tile_object.flags & SPRITE_ANIM_DONE) {
            set_player_direction_frames(movement_interaction_direction_frames);
            state_obj->state++;
        }
        break;

    case GYM_TURN_TO_LANES:
    {
        u16 angle;

        angle = (player->facing + (ANGLE_FULL_TURN - ANGLE_STEP)) & ANGLE_MASK;
        player->facing = angle;
        if (angle == 3 * ANGLE_QUARTER_TURN) {
            set_player_direction_frames(throw_direction_frames);
            state_obj->state++;
        }
    }
        break;

    case GYM_THROW:
        if (reference_tile_object.flags & SPRITE_ANIM_DONE) {
            state_obj->timer = 1;
            set_player_direction_frames(pick_up_direction_frames);
            player->sub_callback = update_gym_lane_selection;
            state_obj->state = GYM_PLAY;
        }
        break;

    case GYM_PLAY:
    {
        row_or_interval = state - (GAME_STATE->gym_high_score / 10);
        if (row_or_interval <= 0) {
            row_or_interval = 1;
        }
        if ((timer % row_or_interval) == 0) {
            obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);

            if (obj != NULL) {
                s32 lane_roll;

                INIT_GYM_SCORE(obj, thrown_object, object_sprite);
                lane_roll = rand();
                thrown_object->target = lane_roll % GYM_LANE_COUNT;
                thrown_object->timer = (rand() & 0x1F) + 0x20;
                position = obj->position;
                position->x.v = WORLD_UNITS(0x2A0);
                position->y.v = WORLD_UNITS(0x380);
                position->z.v = WORLD_UNITS(-64);
                position->velocity_x.v =
                    (((gym_lane_positions[thrown_object->target] +
                       thrown_object->target * 8) << 16) - position->x.v) /
                    thrown_object->timer;
                position->velocity_z.v = WORLD_UNITS(-12);
                position->velocity_y.v = 0x180000 / thrown_object->timer;
                thrown_object->controller = state_obj;
            }
        }
        if (state_obj->flags & GYM_MISSED) {
            player->sub_callback = apply_gravity_and_clamp_to_surface;
            set_player_direction_frames(throw_direction_frames);
            gym_lane_delay = 0;
            gym_lane = GYM_LANE_CENTER;
            view_reference_entity.velocity_x.v = 0;
            state_obj->timer = 0x40;
            state_obj->state++;
        }
    }
        break;

    case GYM_SEND_LAST:
    {
        s32 player_x;

        player_x = view_reference_entity.x.v;
        view_reference_entity.x.v =
            player_x + ((WORLD_UNITS(0x380) - player_x) >> 1);
        if (state_obj->timer <= 0) {
            obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);

            if (obj != NULL) {

                INIT_GYM_SCORE(obj, thrown_object, object_sprite);
                thrown_object->target = GYM_LANE_CENTER;
                thrown_object->timer = 0x20;
                position = obj->position;
                position->x.v = WORLD_UNITS(0x2A0);
                position->y.v = WORLD_UNITS(0x380);
                position->z.v = WORLD_UNITS(-64);
                position->velocity_x.v =
                    (((gym_lane_positions[thrown_object->target] +
                       thrown_object->target * 8) << 16) - position->x.v) /
                    thrown_object->timer;
                position->velocity_z.v = WORLD_UNITS(-12);
                position->velocity_y.v = 0x180000 / thrown_object->timer;
                thrown_object->controller = state_obj;
                thrown_object->state = GYM_OBJECT_LAST_FLY;
            }

            obj = allocate_list_node(NODE_PLAIN_SPRITE, &NODE_HEADER(player)->next);
            if (obj != NULL) {
                obj->update_callback = gym_object_callback;
                register_node(obj, build_menu_line_tile_packets);
                tile = NODE_BODY(obj);
                tile->panel.x = 0x78;
                tile->panel.y = 0x72;
                tile->panel.width = 0x50;
                tile->panel.height = 0x10;
                tile->panel.blend_mode = BLEND_RATE_SUBTRACT;
                tile->panel.flags = MENU_LINE_SEMI_TRANS;
                tile->panel.color = MINIGAME_PANEL_GRAY;
                tile->owner = state_obj;
            }

            obj = allocate_list_node(NODE_PLAIN_SPRITE, &NODE_HEADER(player)->next);
            if (obj != NULL) {
                s32 label_x;
                s32 label_y;

                text_body = NODE_BODY(obj);

                obj->update_callback = remove_gym_text_when_gym_state_clears;
                register_node(obj, build_text_glyph_sprites);
                /* BUG: Nothing asks here whether the tile above was allocated. If that failed and this text's
                 * allocation succeeds, retail reads through the null tile pointer; the low 64 KB is mapped on the
                 * console, so the load does not fault. */
                label_x = tile->panel.x + 4;
                text_body->x = label_x;
                label_y = (u16)tile->panel.y + 4;
                text_body->blend_mode = BLEND_RATE_ADD_QUARTER;
                text_body->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
                text_body->color = COLOR_NEUTRAL;
                text_body->owner = state_obj;
                text_body->text = gym_finish_banner_text_pointer;
                text_body->y = label_y;
            }
            state_obj->state++;
        }
    }
        break;

    case GYM_WAIT_LAST:
        if (player->facing != 0) {
            player->facing =
                (player->facing + ANGLE_STEP) & ANGLE_MASK;
        }
        if (state_obj->flags & GYM_LAST_DONE) {
            state_obj->timer = 6;
            state_obj->state++;
        }
        break;

    case GYM_WAIT_END:
        if (timer <= 0) {
            SD_Call(AUDIO_FADE_SEQUENCE_FAST);
            state_obj->timer = 0x3C;
            state_obj->state = GYM_END;
        }
        break;

    case GYM_END:
        if (timer <= 0) {
            SD_Call(AUDIO_PLAY_SEQUENCE);
            start_player_standing(player, &view_reference_entity, &reference_tile_object);
            state_obj->state = GYM_BEGIN;
        }
        break;

    default:
        break;
    }
}
