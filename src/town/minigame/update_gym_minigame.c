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






/* Update the gym targets, score displays and finish sequence. */
void update_gym_minigame(GymState *state_obj) {
    MenuLineBody *tile = NULL;
    s32 count;
    TownPlayerRecord *main_state = &town_player_record;
    s32 state;
    s16 timer;
    ObjectNodeHeader *obj;
    TextGlyphBody *sprite;
    GymScoreObject *score;
    ObjectPosition *position;
    SpriteFrameState *image;

    state = state_obj->state;
    timer = state_obj->timer - 1;
    state_obj->timer = timer;
    switch (state) {
    case GYM_BEGIN:
        if (test_resident_bit(F_sbs08_pad02) != 0) {
            ObjectPosition *motion;
            s32 angle;

            angle = main_state->facing;
            angle = (angle + ANGLE_FULL_TURN) & 0xFE00;
            main_state->facing = angle;
            SD_Call(AUDIO_FADE_SEQUENCE_FAST);
            clear_resident_bit(F_sbs08_pad02);
            state_obj->timer = 4;
            state_obj->flags = 0;
            state_obj->state++;
            motion = &view_reference_entity;
            motion->velocity_x.v = motion->velocity_y.v = 0;
            motion->velocity_z.v = WORLD_UNITS(-32);
            main_state->action_callback = invoke_object_state_callback;
            main_state->sub_callback = apply_gravity_and_clamp_to_surface;
            state_obj->score = 0;
        }
        break;

    case GYM_TURN:
        main_state->facing =
            (main_state->facing + ANGLE_STEP) & ANGLE_MASK;
        if (state_obj->timer <= 0) {
            ObjectPosition *motion = &view_reference_entity;
            s32 value;

            state_obj->timer = 8;
            motion->velocity_x.v =
                (0x03800000 - motion->x.v) / state_obj->timer;
            value = (0x03800000 - motion->y.v) /
                state_obj->timer;
            motion->velocity_z.v = WORLD_UNITS(-12);
            motion->velocity_y.v = value;
            state_obj->state++;
        }
        break;

    case GYM_GO_TO_PLACE:
    {
        s32 masked_angle;

        masked_angle = ((u16)main_state->facing + ANGLE_STEP) & ANGLE_MASK;
        main_state->facing = masked_angle;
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
        void (*loop_asset)(TextGlyphBody *);
        char **table_base;
        s8 node_flags;
        s16 flag_one;
        ObjectNodeHeader **list_head;

        main_state->facing =
            (main_state->facing + ANGLE_STEP) & ANGLE_MASK;
        if (motion->z.w.i >= query_ground_height(motion)) {
            s32 cur_angle = main_state->facing;

            motion->velocity_x.v = motion->velocity_y.v = 0;
            if ((cur_angle == 0) && (is_runtime_script_or_map_change_pending() == 0)) {
                SD_Call(AUDIO_PLAY_SEQUENCE);
                node_flags = NODE_PLAIN_SPRITE;
                list_head = &NODE_HEADER(main_state)->next;
                flag_one = gym_lane;
                main_state->sub_callback = apply_gravity_and_clamp_to_surface;
                flag_one = 1;
                gym_lane = flag_one;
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
                    tile->panel.color = 0x404040;
                    tile->owner = state_obj;
                }

                count = 1;
                loop_asset = update_linked_four_column_number;
                table_base = gym_score_text_buffer_pointers;
                do {
                    obj = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
                    if (obj != NULL) {
                        sprite = NODE_BODY(obj);

                        obj->update_callback = loop_asset;
                        register_node(obj, build_text_glyph_sprites);
                        sprite->x = 0xCC;
                        sprite->blend_mode = BLEND_RATE_ADD_QUARTER;
                        sprite->y = 0xA4 + count * 0xC;
                        sprite->clut = CLUT_ID(0, 498);
                        sprite->color = COLOR_NEUTRAL;
                        sprite->owner = state_obj;
                        sprite->number = count ? &state_obj->score : &GAME_STATE->gym_high_score;
                        sprite->text = table_base[count];
                    }
                    count--;
                } while (count >= 0);

                obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
                if (obj != NULL) {

                    score = NODE_BODY(obj);

                    obj->update_callback = update_gym_score_object;
                    register_node(obj, project_sprite_chain);
                    image = obj->sprite;
                    image->scale_x = image->scale_y = ONE;
                    image->source = &gym_sprite_source;
                    image->frame_index = 0;
                    image->frame_ticks = 0;
                    image->color.word = COLOR_NEUTRAL;
                    position = obj->position;
                    position->x.v = WORLD_UNITS(0x380);
                    position->y.v = WORLD_UNITS(0x3C0);
                    position->z.v = 0;
                    score->controller = state_obj;
                    score->state = GYM_OBJECT_FIRST;
                    score->timer = 4;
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

        angle = (main_state->facing + 0xE00) & ANGLE_MASK;
        main_state->facing = angle;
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
            main_state->sub_callback = update_gym_lane_selection;
            state_obj->state = GYM_PLAY;
        }
        break;

    case GYM_PLAY:
    {
        count = state - (GAME_STATE->gym_high_score / 10);
        if (count <= 0) {
            count = 1;
        }
        if ((timer % count) == 0) {
            obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);

            if (obj != NULL) {
                s32 random;

                score = NODE_BODY(obj);
                obj->update_callback = update_gym_score_object;
                register_node(obj, project_sprite_chain);
                image = obj->sprite;
                image->scale_x = image->scale_y = ONE;
                image->source = &gym_sprite_source;
                image->frame_index = 0;
                image->frame_ticks = 0;
                image->color.word = COLOR_NEUTRAL;
                random = rand();
                score->target = random % 3;
                score->timer = (rand() & 0x1F) + 0x20;
                position = obj->position;
                position->x.v = WORLD_UNITS(0x2A0);
                position->y.v = WORLD_UNITS(0x380);
                position->z.v = WORLD_UNITS(-64);
                position->velocity_x.v =
                    (((gym_lane_positions[score->target] +
                       score->target * 8) << 16) - position->x.v) /
                    score->timer;
                position->velocity_z.v = WORLD_UNITS(-12);
                position->velocity_y.v = 0x180000 / score->timer;
                score->controller = state_obj;
            }
        }
        if (state_obj->flags & GYM_MISSED) {
            main_state->sub_callback = apply_gravity_and_clamp_to_surface;
            set_player_direction_frames(throw_direction_frames);
            gym_lane_delay = 0;
            gym_lane = 1;
            view_reference_entity.velocity_x.v = 0;
            state_obj->timer = 0x40;
            state_obj->state++;
        }
    }
        break;

    case GYM_SEND_LAST:
    {
        s32 current;

        current = view_reference_entity.x.v;
        view_reference_entity.x.v =
            current + ((0x03800000 - current) >> 1);
        if (state_obj->timer <= 0) {
            obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);

            if (obj != NULL) {

                score = NODE_BODY(obj);
                obj->update_callback = update_gym_score_object;
                register_node(obj, project_sprite_chain);
                image = obj->sprite;
                image->scale_x = image->scale_y = ONE;
                image->source = &gym_sprite_source;
                image->frame_index = 0;
                image->frame_ticks = 0;
                image->color.word = COLOR_NEUTRAL;
                score->target = 1;
                score->timer = 0x20;
                position = obj->position;
                position->x.v = WORLD_UNITS(0x2A0);
                position->y.v = WORLD_UNITS(0x380);
                position->z.v = WORLD_UNITS(-64);
                position->velocity_x.v =
                    (((gym_lane_positions[score->target] +
                       score->target * 8) << 16) - position->x.v) /
                    score->timer;
                position->velocity_z.v = WORLD_UNITS(-12);
                position->velocity_y.v = 0x180000 / score->timer;
                score->controller = state_obj;
                score->state = GYM_OBJECT_LAST_FLY;
            }

            obj = allocate_list_node(NODE_PLAIN_SPRITE, &NODE_HEADER(main_state)->next);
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
                tile->panel.color = 0x404040;
                tile->owner = state_obj;
            }

            obj = allocate_list_node(NODE_PLAIN_SPRITE, &NODE_HEADER(main_state)->next);
            if (obj != NULL) {
                s32 first;
                s32 second;
                s32 color;
                char *base;

                sprite = NODE_BODY(obj);

                obj->update_callback = remove_gym_text_when_gym_state_clears;
                register_node(obj, build_text_glyph_sprites);
                /* BUG: Nothing asks here whether the tile above was allocated. If that failed and this text's
                 * allocation succeeds, retail reads through the null tile pointer; the low 64 KB is mapped on the
                 * console, so the load does not fault. */
                first = tile->panel.x + 4;
                sprite->x = first;
                second = (u16)tile->panel.y + 4;
                sprite->blend_mode = BLEND_RATE_ADD_QUARTER;
                base = gym_finish_banner_text_pointer;
                sprite->clut = CLUT_ID(0, 498);
                color = COLOR_NEUTRAL;
                sprite->color = color;
                sprite->owner = state_obj;
                sprite->text = base;
                sprite->y = second;
            }
            state_obj->state++;
        }
    }
        break;

    case GYM_WAIT_LAST:
        if (main_state->facing != 0) {
            main_state->facing =
                (main_state->facing + ANGLE_STEP) & ANGLE_MASK;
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
            start_player_standing(main_state, &view_reference_entity, &reference_tile_object);
            state_obj->state = GYM_BEGIN;
        }
        break;

    default:
        break;
    }
}
